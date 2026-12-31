#pragma once

#include "openadsb/sdr/ISdrDevice.hpp"
#include "openadsb/aircraft_tracker.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace openadsb::android_runtime {

enum class ReceiverSessionPhase : std::int64_t {
    Idle = 0,
    Connecting = 1,
    Streaming = 2,
    Reconnecting = 3,
    Stopping = 4,
    Error = 5,
};

struct ReceiverSessionSnapshot {
    ReceiverSessionPhase phase{ReceiverSessionPhase::Idle};
    bool connected{};
    std::uint64_t accepted_iq_blocks{};
    std::uint64_t processed_iq_samples{};
    std::uint64_t preamble_candidates{};
    std::uint64_t candidate_frames{};
    std::uint64_t crc_valid_df17_frames{};
    std::uint64_t decoded_messages{};
    std::uint64_t tracked_aircraft{};
    std::uint64_t last_iq_age_ms{};
    bool has_received_iq{};
    std::string last_error;
};

// JNI-independent, thread-safe owner for one RTL-TCP receiver session.
// Handles are opaque monotonic tokens and are never raw native pointers.
class ReceiverSessionRegistry final {
public:
    ReceiverSessionRegistry();
    ~ReceiverSessionRegistry();
    ReceiverSessionRegistry(const ReceiverSessionRegistry&) = delete;
    ReceiverSessionRegistry& operator=(const ReceiverSessionRegistry&) = delete;

    std::uint64_t create(std::string host, std::uint16_t port) noexcept;
    bool configure(std::uint64_t handle,
                   const sdr::DeviceConfig& config,
                   std::string& error) noexcept;
    bool start(std::uint64_t handle, std::string& error) noexcept;
    bool stop(std::uint64_t handle, std::string& error) noexcept;
    bool destroy(std::uint64_t handle) noexcept;
    std::optional<ReceiverSessionSnapshot> snapshot(std::uint64_t handle) const noexcept;
    std::vector<AircraftSummary> aircraftSnapshot(std::uint64_t handle,
                                                  std::size_t max_aircraft) const noexcept;
    std::string lastError(std::uint64_t handle) const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

ReceiverSessionRegistry& receiverSessionRegistry() noexcept;

} // namespace openadsb::android_runtime
