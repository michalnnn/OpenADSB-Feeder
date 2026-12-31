#include "openadsb/receiver_pipeline.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace openadsb {

ReceiverPipeline::ReceiverPipeline(std::uint64_t capture_epoch_ms,
                                   std::size_t max_aircraft,
                                   std::size_t max_position_history,
                                   IqDemodulatorConfig demodulator_config)
    : demodulator_(capture_epoch_ms, demodulator_config),
      tracker_(max_aircraft, max_position_history) {}

IqBlockResult ReceiverPipeline::processIqBlock(const std::vector<IqSample>& samples,
                                               std::uint64_t first_sample_index) {
    if (std::any_of(samples.begin(), samples.end(), [](const IqSample& sample) {
            return !std::isfinite(sample.i) || !std::isfinite(sample.q);
        })) {
        demodulator_.reset();
        return IqBlockResult{IqInputStatus::InvalidComplexSamples, {}};
    }
    const auto sample_count = static_cast<std::uint64_t>(samples.size());
    if (sample_count > std::numeric_limits<std::uint64_t>::max() - first_sample_index) {
        demodulator_.reset();
        return IqBlockResult{IqInputStatus::InvalidSampleIndexRange, {}};
    }
    IqBlockResult result;
    auto frames = demodulator_.processBlock(samples, first_sample_index);
    result.frames.reserve(frames.size());
    for (auto& frame : frames) {
        const auto status = tracker_.ingest(frame.message);
        result.frames.push_back(TrackedIqFrame{std::move(frame), status});
    }
    return result;
}

IqBlockResult ReceiverPipeline::processUnsigned8BitIqBlock(
    const std::vector<std::uint8_t>& interleaved,
    std::uint64_t first_sample_index) {
    if ((interleaved.size() % 2U) == 0U) {
        const auto sample_count = static_cast<std::uint64_t>(interleaved.size() / 2U);
        if (sample_count > std::numeric_limits<std::uint64_t>::max() - first_sample_index) {
            demodulator_.reset();
            return IqBlockResult{IqInputStatus::InvalidSampleIndexRange, {}};
        }
    }
    std::vector<IqSample> samples;
    if (!convertUnsigned8BitIq(interleaved, samples)) {
        demodulator_.reset();
        return IqBlockResult{IqInputStatus::InvalidInterleavedSamples, {}};
    }
    return processIqBlock(samples, first_sample_index);
}

const IqDemodulatorStatistics& ReceiverPipeline::demodulatorStatistics() const noexcept {
    return demodulator_.statistics();
}

bool ReceiverPipeline::setSurfaceReferenceCoordinates(const Coordinates& reference) {
    return tracker_.setSurfaceReferenceCoordinates(reference);
}

std::size_t ReceiverPipeline::trackedAircraftCount() const noexcept {
    return tracker_.size();
}

std::vector<AircraftState> ReceiverPipeline::aircraftSnapshot() const {
    return tracker_.snapshot();
}

std::vector<AircraftSummary> ReceiverPipeline::aircraftSummarySnapshot(std::size_t max_aircraft) const {
    return tracker_.summarySnapshot(max_aircraft);
}

std::size_t ReceiverPipeline::expireStaleAircraft(std::uint64_t now_ms, std::uint64_t timeout_ms) {
    return tracker_.expireStale(now_ms, timeout_ms);
}

void ReceiverPipeline::resetStream() noexcept {
    demodulator_.reset();
}

void ReceiverPipeline::clear() noexcept {
    demodulator_.reset();
    tracker_.clear();
}

} // namespace openadsb
