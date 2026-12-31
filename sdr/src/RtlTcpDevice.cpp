#include "openadsb/sdr/RtlTcpDevice.hpp"

#include "openadsb/sdr/RtlTcpClient.hpp"

#include <chrono>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace openadsb::sdr {
namespace {

constexpr std::size_t kMaxSamplesPerRead =
    rtltcp::Client::kMaxIqBytesPerRead / 2U;
constexpr auto kReadTimeout = std::chrono::milliseconds(100);

std::uint64_t monotonicNowNs() noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
}

Result validateConfig(const DeviceConfig& config) {
    const auto common = validateDeviceConfig(config);
    if (!common.ok()) return common;
    if (config.center_frequency_hz > std::numeric_limits<std::uint32_t>::max()) {
        return {ErrorCode::UnsupportedConfiguration,
                "rtl_tcp frequency exceeds its 32-bit command range"};
    }
    if (config.gain_db.has_value()) {
        const double tenths = std::round(*config.gain_db * 10.0);
        if (!std::isfinite(tenths) ||
            tenths < static_cast<double>(std::numeric_limits<std::int32_t>::min()) ||
            tenths > static_cast<double>(std::numeric_limits<std::int32_t>::max())) {
            return {ErrorCode::UnsupportedConfiguration,
                    "manual gain is outside the rtl_tcp command range"};
        }
    }
    return {};
}

Result clientError(const rtltcp::Result& result,
                   ErrorCode code = ErrorCode::IoError) {
    return {code, result.message};
}

} // namespace

RtlTcpDevice::RtlTcpDevice(std::string host, std::uint16_t port)
    : host_(std::move(host)), port_(port) {}

RtlTcpDevice::~RtlTcpDevice() {
    close();
}

DeviceInfo RtlTcpDevice::getDeviceInfo() const {
    return {"rtltcp://" + host_ + ":" + std::to_string(port_),
            "RTL-SDR compatible receiver via rtl_tcp",
            "rtl_tcp server",
            std::nullopt};
}

std::shared_ptr<rtltcp::Client> RtlTcpDevice::clientSnapshot() const {
    std::lock_guard<std::mutex> lock(client_mutex_);
    return client_;
}

Result RtlTcpDevice::open() {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    if (status_.load() != DeviceStatus::Closed) {
        return {ErrorCode::InvalidState, "rtl_tcp device must be closed before it can be opened"};
    }
    if (host_.empty() || port_ == 0U) {
        status_.store(DeviceStatus::Error);
        return {ErrorCode::DeviceNotFound, "rtl_tcp endpoint requires a host and nonzero port"};
    }
    auto client = std::make_shared<rtltcp::Client>();
    const auto connected = client->connect(host_, port_);
    if (!connected.ok()) {
        status_.store(DeviceStatus::Error);
        return clientError(connected, ErrorCode::DeviceNotFound);
    }
    {
        std::lock_guard<std::mutex> lock(client_mutex_);
        client_ = std::move(client);
    }
    config_.reset();
    status_.store(DeviceStatus::Open);
    return {};
}

void RtlTcpDevice::close() noexcept {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    status_.store(DeviceStatus::Closed);
    auto client = clientSnapshot();
    if (client) {
        client->requestStop();
        std::lock_guard<std::mutex> io_lock(io_mutex_);
        client->close();
    }
    {
        std::lock_guard<std::mutex> lock(client_mutex_);
        if (client_ == client) client_.reset();
    }
    config_.reset();
}

Result RtlTcpDevice::configure(const DeviceConfig& config) {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    return applyConfigurationLocked(config);
}

Result RtlTcpDevice::applyConfigurationLocked(const DeviceConfig& config) {
    const auto valid = validateConfig(config);
    if (!valid.ok()) return valid;
    if (status_.load() != DeviceStatus::Open) {
        return {ErrorCode::InvalidState, "rtl_tcp configuration is allowed only while open and stopped"};
    }
    auto client = clientSnapshot();
    if (client) {
        Result configured;
        {
            std::lock_guard<std::mutex> io_lock(io_mutex_);
            configured = configureClient(*client, config);
        }
        if (!configured.ok()) {
            status_.store(DeviceStatus::Error);
            return configured;
        }
    }
    config_ = config;
    return {};
}

Result RtlTcpDevice::configureClient(rtltcp::Client& client,
                                     const DeviceConfig& config) const {
    const auto valid = validateConfig(config);
    if (!valid.ok()) return valid;
    std::optional<std::int32_t> gain_tenths_db;
    if (config.gain_db.has_value()) {
        gain_tenths_db = static_cast<std::int32_t>(std::round(*config.gain_db * 10.0));
    }
    const auto frequency = static_cast<std::uint32_t>(config.center_frequency_hz);
    const auto result = client.configure(frequency, config.sample_rate_hz,
                                         config.agc_enabled, gain_tenths_db,
                                         config.agc_enabled);
    return result.ok() ? Result{} : clientError(result);
}

Result RtlTcpDevice::setFrequency(std::uint64_t frequency_hz) {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    if (!config_) return {ErrorCode::InvalidState, "configure the device before changing its frequency"};
    auto candidate = *config_;
    candidate.center_frequency_hz = frequency_hz;
    return applyConfigurationLocked(candidate);
}

Result RtlTcpDevice::setSampleRate(std::uint32_t sample_rate_hz) {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    if (!config_) return {ErrorCode::InvalidState, "configure the device before changing its sample rate"};
    auto candidate = *config_;
    candidate.sample_rate_hz = sample_rate_hz;
    return applyConfigurationLocked(candidate);
}

Result RtlTcpDevice::setGain(std::optional<double> gain_db) {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    if (!config_) return {ErrorCode::InvalidState, "configure the device before changing its gain"};
    auto candidate = *config_;
    candidate.gain_db = gain_db;
    return applyConfigurationLocked(candidate);
}

Result RtlTcpDevice::setAgc(bool enabled) {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    if (!config_) return {ErrorCode::InvalidState, "configure the device before changing AGC"};
    auto candidate = *config_;
    candidate.agc_enabled = enabled;
    return applyConfigurationLocked(candidate);
}

Result RtlTcpDevice::start() {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    const auto current_status = status_.load();
    if (current_status != DeviceStatus::Open && current_status != DeviceStatus::Error) {
        return {ErrorCode::InvalidState, "rtl_tcp device must be open or recoverable from an error before start"};
    }
    if (!config_) return {ErrorCode::InvalidState, "configure frequency and sample rate before start"};
    if (current_status == DeviceStatus::Error) {
        auto failed_client = clientSnapshot();
        if (failed_client) {
            failed_client->requestStop();
            {
                std::lock_guard<std::mutex> io_lock(io_mutex_);
                failed_client->close();
            }
            std::lock_guard<std::mutex> lock(client_mutex_);
            if (client_ == failed_client) client_.reset();
        }
    }
    auto client = clientSnapshot();
    if (!client) {
        client = std::make_shared<rtltcp::Client>();
        const auto connected = client->connect(host_, port_);
        if (!connected.ok()) {
            status_.store(DeviceStatus::Error);
            return clientError(connected, ErrorCode::DeviceNotFound);
        }
        Result configured;
        {
            std::lock_guard<std::mutex> io_lock(io_mutex_);
            configured = configureClient(*client, *config_);
        }
        if (!configured.ok()) {
            status_.store(DeviceStatus::Error);
            return configured;
        }
        {
            std::lock_guard<std::mutex> lock(client_mutex_);
            client_ = client;
        }
    }
    status_.store(DeviceStatus::Streaming);
    return {};
}

Result RtlTcpDevice::stop() {
    std::lock_guard<std::mutex> control_lock(control_mutex_);
    const auto current = status_.load();
    if (current == DeviceStatus::Open) return {};
    if (current != DeviceStatus::Streaming) {
        return {ErrorCode::InvalidState, "rtl_tcp device is not streaming"};
    }
    status_.store(DeviceStatus::Open);
    auto client = clientSnapshot();
    if (client) {
        client->requestStop();
        std::lock_guard<std::mutex> io_lock(io_mutex_);
        client->close();
    }
    {
        std::lock_guard<std::mutex> lock(client_mutex_);
        if (client_ == client) client_.reset();
    }
    return {};
}

Result RtlTcpDevice::readSamples(SampleBlock& output, std::size_t max_samples) {
    output = {};
    if (max_samples == 0U || max_samples > kMaxSamplesPerRead) {
        return {ErrorCode::UnsupportedConfiguration,
                "rtl_tcp reads are limited to 1..32768 complex samples"};
    }
    if (status_.load() != DeviceStatus::Streaming) {
        return {ErrorCode::InvalidState, "rtl_tcp device is not streaming"};
    }
    auto client = clientSnapshot();
    if (!client) return {ErrorCode::InvalidState, "rtl_tcp device has no active connection"};

    std::vector<std::uint8_t> iq;
    rtltcp::Result received;
    {
        std::lock_guard<std::mutex> io_lock(io_mutex_);
        if (status_.load() != DeviceStatus::Streaming || clientSnapshot() != client) {
            return {ErrorCode::Cancelled, "rtl_tcp read stopped before it began"};
        }
        received = client->readIq(iq, max_samples * 2U, kReadTimeout);
    }
    if (!received.ok() && received.status != rtltcp::Status::Timeout) {
        if (status_.load() != DeviceStatus::Streaming || clientSnapshot() != client) {
            return {ErrorCode::Cancelled, "rtl_tcp read was stopped"};
        }
        status_.store(DeviceStatus::Error);
        return received.status == rtltcp::Status::Cancelled
                   ? Result{ErrorCode::Cancelled, received.message}
                   : clientError(received);
    }
    if (status_.load() != DeviceStatus::Streaming || clientSnapshot() != client) {
        return {ErrorCode::Cancelled, "rtl_tcp read was stopped"};
    }

    output.monotonic_timestamp_ns = monotonicNowNs();
    output.overrun_status = OverrunStatus::Unknown;
    if (received.status == rtltcp::Status::Timeout) return {};
    output.samples.reserve(iq.size() / 2U);
    for (std::size_t index = 0; index + 1U < iq.size(); index += 2U) {
        const float in_phase = (static_cast<float>(iq[index]) - 128.0F) / 128.0F;
        const float quadrature = (static_cast<float>(iq[index + 1U]) - 128.0F) / 128.0F;
        output.samples.emplace_back(in_phase, quadrature);
    }
    return {};
}

DeviceStatus RtlTcpDevice::getStatus() const noexcept {
    return status_.load();
}

} // namespace openadsb::sdr
