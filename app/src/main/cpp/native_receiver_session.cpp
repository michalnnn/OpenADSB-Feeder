#include "native_receiver_session.hpp"

#include "openadsb/receiver_pipeline.hpp"
#include "openadsb/sdr/RtlTcpDevice.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <limits>
#include <map>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace openadsb::android_runtime {
namespace {

constexpr std::size_t kSamplesPerRead = 4096U;
constexpr auto kInitialReconnectDelay = std::chrono::milliseconds(250);
constexpr auto kMaximumReconnectDelay = std::chrono::milliseconds(8000);
constexpr std::size_t kMaximumErrorLength = 512U;
constexpr std::uint64_t kAircraftStaleTimeoutMs = 60000U;

std::uint64_t wallClockNowMs() noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
}

std::string boundedError(std::string error) {
    if (error.size() > kMaximumErrorLength) error.resize(kMaximumErrorLength);
    return error;
}

std::uint64_t saturatedAdd(std::uint64_t value, std::uint64_t increment) noexcept {
    if (increment > std::numeric_limits<std::uint64_t>::max() - value) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return value + increment;
}

} // namespace

class ReceiverSession final {
public:
    ReceiverSession(std::string host, std::uint16_t port)
        : device_(std::move(host), port), pipeline_(std::make_unique<ReceiverPipeline>(wallClockNowMs())) {}

    ~ReceiverSession() { shutdown(); }

    bool configure(const sdr::DeviceConfig& config, std::string& error) noexcept {
        try {
            std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
            if (destroyed_) {
                error = "Receiver session has been destroyed";
                return false;
            }
            if (worker_.joinable()) {
                const auto current = phase();
                if (current == ReceiverSessionPhase::Error || current == ReceiverSessionPhase::Idle) {
                    worker_.join();
                } else {
                    error = "Stop the receiver before changing its configuration";
                    return false;
                }
            }
            const auto validation = sdr::validateDeviceConfig(config);
            if (!validation.ok()) {
                error = validation.message;
                return false;
            }
            if (config.center_frequency_hz > std::numeric_limits<std::uint32_t>::max()) {
                error = "Center frequency exceeds rtl_tcp command range";
                return false;
            }
            config_ = config;
            configured_ = true;
            error.clear();
            return true;
        } catch (const std::exception&) {
            error = "Receiver configuration failed";
            return false;
        } catch (...) {
            error = "Receiver configuration failed";
            return false;
        }
    }

    bool start(std::string& error) noexcept {
        try {
            std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
            if (destroyed_) {
                error = "Receiver session has been destroyed";
                return false;
            }
            if (!configured_) {
                error = "Configure the receiver before starting it";
                return false;
            }
            if (worker_.joinable()) {
                const auto current = phase();
                if (current == ReceiverSessionPhase::Connecting ||
                    current == ReceiverSessionPhase::Streaming ||
                    current == ReceiverSessionPhase::Reconnecting) {
                    error.clear();
                    return true;
                }
                if (current == ReceiverSessionPhase::Stopping) {
                    error = "Receiver is stopping";
                    return false;
                }
                worker_.join();
            }
            stop_requested_.store(false, std::memory_order_release);
            {
                std::lock_guard<std::mutex> pipeline_lock(pipeline_mutex_);
                pipeline_ = std::make_unique<ReceiverPipeline>(wallClockNowMs());
            }
            sample_index_ = 0U;
            {
                std::lock_guard<std::mutex> state_lock(state_mutex_);
                state_ = ReceiverSessionSnapshot{};
                has_last_iq_time_ = false;
                state_.phase = ReceiverSessionPhase::Connecting;
            }
            worker_ = std::thread(&ReceiverSession::run, this);
            error.clear();
            return true;
        } catch (const std::exception&) {
            setState(ReceiverSessionPhase::Error, false, "Receiver worker could not start");
            error = "Receiver worker could not start";
            return false;
        } catch (...) {
            setState(ReceiverSessionPhase::Error, false, "Receiver worker could not start");
            error = "Receiver worker could not start";
            return false;
        }
    }

    bool stop(std::string& error) noexcept {
        try {
            std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
            if (destroyed_) {
                error.clear();
                return true;
            }
            stopLocked();
            error.clear();
            return true;
        } catch (...) {
            error = "Receiver cleanup failed";
            return false;
        }
    }

    void shutdown() noexcept {
        try {
            std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
            if (destroyed_) return;
            destroyed_ = true;
            stopLocked();
        } catch (...) {
            // Destruction must never let a C++ exception cross JNI or a destructor.
        }
    }

    ReceiverSessionSnapshot snapshot() const noexcept {
        ReceiverSessionSnapshot result;
        try {
            {
                std::lock_guard<std::mutex> state_lock(state_mutex_);
                result = state_;
                if (has_last_iq_time_) {
                    const auto age = std::chrono::steady_clock::now() - last_iq_time_;
                    result.last_iq_age_ms = static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::milliseconds>(age).count());
                    result.has_received_iq = true;
                }
            }
            {
                std::lock_guard<std::mutex> pipeline_lock(pipeline_mutex_);
                if (pipeline_) {
                    (void)pipeline_->expireStaleAircraft(wallClockNowMs(), kAircraftStaleTimeoutMs);
                    const auto& statistics = pipeline_->demodulatorStatistics();
                    result.preamble_candidates = statistics.preamble_candidates;
                    result.candidate_frames = statistics.frame_candidates;
                    result.crc_valid_df17_frames = statistics.crc_valid_df17_frames;
                    result.tracked_aircraft = pipeline_->trackedAircraftCount();
                }
            }
        } catch (...) {
            result.phase = ReceiverSessionPhase::Error;
            result.connected = false;
            result.last_error = "Could not read receiver diagnostics";
        }
        return result;
    }

    std::vector<AircraftSummary> aircraftSnapshot(std::size_t max_aircraft) const noexcept {
        try {
            std::lock_guard<std::mutex> pipeline_lock(pipeline_mutex_);
            if (!pipeline_) return {};
            (void)pipeline_->expireStaleAircraft(wallClockNowMs(), kAircraftStaleTimeoutMs);
            return pipeline_->aircraftSummarySnapshot(max_aircraft);
        } catch (...) {
            return {};
        }
    }

private:
    ReceiverSessionPhase phase() const noexcept {
        std::lock_guard<std::mutex> state_lock(state_mutex_);
        return state_.phase;
    }

    void setState(ReceiverSessionPhase phase,
                  bool connected,
                  std::string error) noexcept {
        try {
            std::lock_guard<std::mutex> state_lock(state_mutex_);
            state_.phase = phase;
            state_.connected = connected;
            state_.last_error = boundedError(std::move(error));
        } catch (...) {
            // Preserve a non-throwing worker/status boundary.
        }
    }

    void stopLocked() {
        stop_requested_.store(true, std::memory_order_release);
        reconnect_condition_.notify_all();
        if (worker_.joinable()) {
            setState(ReceiverSessionPhase::Stopping, false, {});
            // RtlTcpDevice::stop requests cancellation before waiting for its read lock.
            (void)device_.stop();
            if (worker_.get_id() != std::this_thread::get_id()) worker_.join();
        }
        device_.close();
        setState(ReceiverSessionPhase::Idle, false, {});
    }

    bool waitBeforeReconnect(std::chrono::milliseconds delay) {
        std::unique_lock<std::mutex> wait_lock(reconnect_mutex_);
        return reconnect_condition_.wait_for(wait_lock, delay, [this] {
            return stop_requested_.load(std::memory_order_acquire);
        });
    }

    void run() noexcept {
        bool ever_connected = false;
        bool fatal_error = false;
        std::chrono::milliseconds reconnect_delay = kInitialReconnectDelay;
        try {
            while (!stop_requested_.load(std::memory_order_acquire)) {
                setState(ever_connected ? ReceiverSessionPhase::Reconnecting
                                        : ReceiverSessionPhase::Connecting,
                         false, snapshot().last_error);
                std::string failure;
                const auto opened = device_.open();
                bool stream_started = false;
                if (!opened.ok()) {
                    failure = opened.message;
                } else if (!stop_requested_.load(std::memory_order_acquire)) {
                    const auto configured = device_.configure(*config_);
                    if (!configured.ok()) {
                        failure = configured.message;
                        fatal_error = configured.error == sdr::ErrorCode::UnsupportedConfiguration;
                    } else if (!stop_requested_.load(std::memory_order_acquire)) {
                        const auto started = device_.start();
                        if (!started.ok()) failure = started.message;
                        else stream_started = true;
                    }
                }

                if (stream_started) {
                    ever_connected = true;
                    reconnect_delay = kInitialReconnectDelay;
                    setState(ReceiverSessionPhase::Streaming, true, {});
                    {
                        std::lock_guard<std::mutex> pipeline_lock(pipeline_mutex_);
                        pipeline_->resetStream();
                    }
                    while (!stop_requested_.load(std::memory_order_acquire)) {
                        sdr::SampleBlock block;
                        const auto read = device_.readSamples(block, kSamplesPerRead);
                        if (stop_requested_.load(std::memory_order_acquire) ||
                            read.error == sdr::ErrorCode::Cancelled) {
                            break;
                        }
                        if (!read.ok()) {
                            failure = read.message;
                            break;
                        }
                        if (block.samples.empty()) continue;
                        if (block.samples.size() >
                            std::numeric_limits<std::uint64_t>::max() - sample_index_) {
                            failure = "IQ sample index exceeded its supported range";
                            fatal_error = true;
                            break;
                        }

                        std::vector<IqSample> converted;
                        converted.reserve(block.samples.size());
                        for (const auto& sample : block.samples) {
                            converted.push_back(IqSample{sample.real(), sample.imag()});
                        }
                        IqBlockResult processed;
                        {
                            std::lock_guard<std::mutex> pipeline_lock(pipeline_mutex_);
                            processed = pipeline_->processIqBlock(converted, sample_index_);
                        }
                        if (processed.input_status != IqInputStatus::Accepted) {
                            failure = "Shared IQ pipeline rejected a receiver block";
                            fatal_error = true;
                            break;
                        }
                        sample_index_ += static_cast<std::uint64_t>(block.samples.size());
                        const auto now = std::chrono::steady_clock::now();
                        {
                            std::lock_guard<std::mutex> state_lock(state_mutex_);
                            state_.accepted_iq_blocks = saturatedAdd(state_.accepted_iq_blocks, 1U);
                            state_.processed_iq_samples = saturatedAdd(
                                state_.processed_iq_samples,
                                static_cast<std::uint64_t>(block.samples.size()));
                            state_.decoded_messages = saturatedAdd(
                                state_.decoded_messages,
                                static_cast<std::uint64_t>(processed.frames.size()));
                            last_iq_time_ = now;
                            has_last_iq_time_ = true;
                        }
                    }
                    if (stop_requested_.load(std::memory_order_acquire)) break;
                }

                device_.close();
                if (stop_requested_.load(std::memory_order_acquire)) break;
                if (fatal_error) {
                    setState(ReceiverSessionPhase::Error, false, failure);
                    return;
                }
                if (failure.empty()) failure = "rtl_tcp receiver connection ended";
                setState(ReceiverSessionPhase::Reconnecting, false, failure);
                if (waitBeforeReconnect(reconnect_delay)) break;
                reconnect_delay = std::min(reconnect_delay * 2, kMaximumReconnectDelay);
            }
        } catch (const std::exception&) {
            device_.close();
            setState(ReceiverSessionPhase::Error, false, "Receiver worker encountered an internal error");
            return;
        } catch (...) {
            device_.close();
            setState(ReceiverSessionPhase::Error, false, "Receiver worker encountered an internal error");
            return;
        }
        device_.close();
        if (stop_requested_.load(std::memory_order_acquire)) {
            setState(ReceiverSessionPhase::Idle, false, {});
        } else {
            setState(ReceiverSessionPhase::Error, false, "Receiver worker stopped unexpectedly");
        }
    }

    sdr::RtlTcpDevice device_;
    std::unique_ptr<ReceiverPipeline> pipeline_;
    std::optional<sdr::DeviceConfig> config_;
    bool configured_{};
    mutable std::mutex lifecycle_mutex_;
    mutable std::mutex state_mutex_;
    mutable std::mutex pipeline_mutex_;
    std::mutex reconnect_mutex_;
    std::condition_variable reconnect_condition_;
    std::thread worker_;
    std::atomic<bool> stop_requested_{false};
    bool destroyed_{};
    std::uint64_t sample_index_{};
    std::chrono::steady_clock::time_point last_iq_time_{};
    bool has_last_iq_time_{};
    ReceiverSessionSnapshot state_;
};

struct ReceiverSessionRegistry::Impl {
    mutable std::mutex mutex;
    std::map<std::uint64_t, std::shared_ptr<ReceiverSession>> sessions;
    std::uint64_t next_handle{1U};
};

ReceiverSessionRegistry::ReceiverSessionRegistry() : impl_(std::make_unique<Impl>()) {}
ReceiverSessionRegistry::~ReceiverSessionRegistry() = default;

std::uint64_t ReceiverSessionRegistry::create(std::string host, std::uint16_t port) noexcept {
    try {
        if (host.empty() || host.size() > 253U || port == 0U) return 0U;
        auto session = std::make_shared<ReceiverSession>(std::move(host), port);
        std::lock_guard<std::mutex> lock(impl_->mutex);
        if (impl_->next_handle == 0U ||
            impl_->next_handle > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            return 0U;
        }
        const auto handle = impl_->next_handle++;
        impl_->sessions.emplace(handle, std::move(session));
        return handle;
    } catch (...) {
        return 0U;
    }
}

bool ReceiverSessionRegistry::configure(std::uint64_t handle,
                                        const sdr::DeviceConfig& config,
                                        std::string& error) noexcept {
    try {
        std::shared_ptr<ReceiverSession> session;
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            const auto found = impl_->sessions.find(handle);
            if (found == impl_->sessions.end()) {
                error = "Invalid native receiver handle";
                return false;
            }
            session = found->second;
        }
        return session->configure(config, error);
    } catch (...) {
        error = "Receiver configuration failed";
        return false;
    }
}

bool ReceiverSessionRegistry::start(std::uint64_t handle, std::string& error) noexcept {
    try {
        std::shared_ptr<ReceiverSession> session;
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            const auto found = impl_->sessions.find(handle);
            if (found == impl_->sessions.end()) {
                error = "Invalid native receiver handle";
                return false;
            }
            session = found->second;
        }
        return session->start(error);
    } catch (...) {
        error = "Receiver worker could not start";
        return false;
    }
}

bool ReceiverSessionRegistry::stop(std::uint64_t handle, std::string& error) noexcept {
    try {
        std::shared_ptr<ReceiverSession> session;
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            const auto found = impl_->sessions.find(handle);
            if (found == impl_->sessions.end()) {
                error = "Invalid native receiver handle";
                return false;
            }
            session = found->second;
        }
        return session->stop(error);
    } catch (...) {
        error = "Receiver cleanup failed";
        return false;
    }
}

bool ReceiverSessionRegistry::destroy(std::uint64_t handle) noexcept {
    try {
        std::shared_ptr<ReceiverSession> session;
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            const auto found = impl_->sessions.find(handle);
            if (found == impl_->sessions.end()) return false;
            session = std::move(found->second);
            impl_->sessions.erase(found);
        }
        session->shutdown();
        return true;
    } catch (...) {
        return false;
    }
}

std::optional<ReceiverSessionSnapshot> ReceiverSessionRegistry::snapshot(
    std::uint64_t handle) const noexcept {
    try {
        std::shared_ptr<ReceiverSession> session;
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            const auto found = impl_->sessions.find(handle);
            if (found == impl_->sessions.end()) return std::nullopt;
            session = found->second;
        }
        return session->snapshot();
    } catch (...) {
        return std::nullopt;
    }
}

std::vector<AircraftSummary> ReceiverSessionRegistry::aircraftSnapshot(
    std::uint64_t handle, std::size_t max_aircraft) const noexcept {
    try {
        std::shared_ptr<ReceiverSession> session;
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            const auto found = impl_->sessions.find(handle);
            if (found == impl_->sessions.end()) return {};
            session = found->second;
        }
        return session->aircraftSnapshot(max_aircraft);
    } catch (...) {
        return {};
    }
}

std::string ReceiverSessionRegistry::lastError(std::uint64_t handle) const noexcept {
    const auto current = snapshot(handle);
    return current.has_value() ? current->last_error : "Invalid native receiver handle";
}

ReceiverSessionRegistry& receiverSessionRegistry() noexcept {
    static ReceiverSessionRegistry registry;
    return registry;
}

} // namespace openadsb::android_runtime
