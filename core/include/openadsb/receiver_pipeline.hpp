#pragma once

#include "openadsb/aircraft_tracker.hpp"
#include "openadsb/iq_demodulator.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace openadsb {

struct TrackedIqFrame {
    DecodedIqFrame decoded_frame;
    TrackerUpdateStatus tracker_status{TrackerUpdateStatus::RejectedInvalid};
};

enum class IqInputStatus {
    Accepted,
    InvalidInterleavedSamples,
    InvalidComplexSamples,
    InvalidSampleIndexRange,
};

struct IqBlockResult {
    IqInputStatus input_status{IqInputStatus::Accepted};
    std::vector<TrackedIqFrame> frames;
};

// Small, serialized pipeline joining IQ demodulation to the common tracker.
// The caller owns hardware acquisition and must synchronize shared access.
class ReceiverPipeline {
public:
    explicit ReceiverPipeline(std::uint64_t capture_epoch_ms = 0,
                              std::size_t max_aircraft = 4096,
                              std::size_t max_position_history = 64,
                              IqDemodulatorConfig demodulator_config = {});

    IqBlockResult processIqBlock(const std::vector<IqSample>& samples,
                                 std::uint64_t first_sample_index);
    IqBlockResult processUnsigned8BitIqBlock(const std::vector<std::uint8_t>& interleaved,
                                             std::uint64_t first_sample_index);
    const IqDemodulatorStatistics& demodulatorStatistics() const noexcept;
    bool setSurfaceReferenceCoordinates(const Coordinates& reference);
    std::vector<AircraftState> aircraftSnapshot() const;
    std::vector<AircraftSummary> aircraftSummarySnapshot(std::size_t max_aircraft) const;
    std::size_t expireStaleAircraft(std::uint64_t now_ms, std::uint64_t timeout_ms);
    std::size_t trackedAircraftCount() const noexcept;
    void resetStream() noexcept;
    void clear() noexcept;

private:
    IqDemodulator demodulator_;
    AircraftTracker tracker_;
};

} // namespace openadsb
