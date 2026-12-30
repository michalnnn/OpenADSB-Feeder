#pragma once

#include "openadsb/modes.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace openadsb {

constexpr std::uint32_t kModeSIqSampleRateHz = 2000000;

struct IqSample {
    float i{};
    float q{};
};

// Converts interleaved unsigned 8-bit I,Q samples to approximately [-1, 1).
// An odd byte count is rejected. An empty input is a valid empty block.
bool convertUnsigned8BitIq(const std::vector<std::uint8_t>& interleaved,
                           std::vector<IqSample>& output);

struct DecodedIqFrame {
    std::uint64_t first_sample_index{};
    Df17Message message;
};

struct IqDemodulatorStatistics {
    std::uint64_t preamble_candidates{};
    std::uint64_t frame_candidates{};
    std::uint64_t crc_valid_df17_frames{};
};

struct IqDemodulatorConfig {
    float minimum_pulse_power{0.01F};
    float minimum_preamble_to_gap_ratio{3.0F};
    float minimum_data_pulse_power{0.01F};
};

// Streaming magnitude/PPM demodulator for complex IQ at exactly 2 MS/s.
// It retains incomplete frame tails between contiguous blocks and resets its
// buffered samples when the caller reports a discontinuity in sample indices.
// Only CRC-valid 112-bit DF17 frames are returned.
class IqDemodulator {
public:
    // capture_epoch_ms is the wall-clock time corresponding to absolute sample
    // index zero used in processBlock calls.
    explicit IqDemodulator(std::uint64_t capture_epoch_ms = 0,
                           IqDemodulatorConfig config = {});

    std::vector<DecodedIqFrame> processBlock(const std::vector<IqSample>& samples,
                                              std::uint64_t first_sample_index);
    const IqDemodulatorStatistics& statistics() const noexcept;
    void reset() noexcept;

private:
    std::uint64_t capture_epoch_ms_;
    IqDemodulatorConfig config_;
    std::vector<IqSample> pending_samples_;
    std::uint64_t pending_first_sample_index_{};
    bool has_pending_index_{};
    IqDemodulatorStatistics statistics_;
};

} // namespace openadsb
