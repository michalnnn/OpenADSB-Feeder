#include "openadsb/iq_demodulator.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace openadsb {
namespace {

constexpr std::size_t kPreambleSamples = 16;
constexpr std::size_t kDf17DataBits = 112;
constexpr std::size_t kDf17FrameSamples = kPreambleSamples + kDf17DataBits * 2;
constexpr std::array<std::size_t, 4> kPreamblePulseSlots{0, 2, 7, 9};

float power(const IqSample& sample) noexcept {
    return sample.i * sample.i + sample.q * sample.q;
}

void incrementSaturated(std::uint64_t& value) noexcept {
    if (value != std::numeric_limits<std::uint64_t>::max()) {
        ++value;
    }
}

bool hasPreamble(const std::vector<IqSample>& samples,
                 std::size_t offset,
                 const IqDemodulatorConfig& config) noexcept {
    std::array<bool, kPreambleSamples> pulse_slot{};
    float pulse_power = 0.0F;
    for (const auto slot : kPreamblePulseSlots) {
        pulse_slot[slot] = true;
        const auto value = power(samples[offset + slot]);
        if (!std::isfinite(value) || value < config.minimum_pulse_power) {
            return false;
        }
        pulse_power += value;
    }

    float gap_power = 0.0F;
    std::size_t gap_count = 0;
    for (std::size_t slot = 0; slot < kPreambleSamples; ++slot) {
        if (!pulse_slot[slot]) {
            gap_power += power(samples[offset + slot]);
            ++gap_count;
        }
    }
    pulse_power /= static_cast<float>(kPreamblePulseSlots.size());
    gap_power /= static_cast<float>(gap_count);
    if (!std::isfinite(pulse_power) || !std::isfinite(gap_power)) {
        return false;
    }
    return pulse_power >= std::max(config.minimum_pulse_power,
                                   gap_power * config.minimum_preamble_to_gap_ratio);
}

std::array<std::uint8_t, 14> sliceDf17(const std::vector<IqSample>& samples,
                                       std::size_t offset,
                                       float minimum_data_pulse_power,
                                       bool& valid) noexcept {
    std::array<std::uint8_t, 14> frame{};
    valid = true;
    for (std::size_t bit = 0; bit < kDf17DataBits; ++bit) {
        const auto first_half = power(samples[offset + kPreambleSamples + bit * 2]);
        const auto second_half = power(samples[offset + kPreambleSamples + bit * 2 + 1]);
        if (!std::isfinite(first_half) || !std::isfinite(second_half) ||
            std::max(first_half, second_half) < minimum_data_pulse_power) {
            valid = false;
            return frame;
        }
        const auto value = first_half > second_half ? 1U : 0U;
        frame[bit / 8] = static_cast<std::uint8_t>(
            (frame[bit / 8] << 1) | value);
    }
    return frame;
}

std::uint64_t timestampForSample(std::uint64_t epoch_ms,
                                 std::uint64_t sample_index) noexcept {
    constexpr std::uint64_t samples_per_millisecond = kModeSIqSampleRateHz / 1000U;
    const auto offset_ms = sample_index / samples_per_millisecond;
    if (offset_ms > std::numeric_limits<std::uint64_t>::max() - epoch_ms) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return epoch_ms + offset_ms;
}

} // namespace

bool convertUnsigned8BitIq(const std::vector<std::uint8_t>& interleaved,
                           std::vector<IqSample>& output) {
    if ((interleaved.size() % 2U) != 0U) {
        output.clear();
        return false;
    }
    output.clear();
    output.reserve(interleaved.size() / 2U);
    for (std::size_t index = 0; index < interleaved.size(); index += 2U) {
        output.push_back(IqSample{
            (static_cast<float>(interleaved[index]) - 128.0F) / 128.0F,
            (static_cast<float>(interleaved[index + 1U]) - 128.0F) / 128.0F,
        });
    }
    return true;
}

IqDemodulator::IqDemodulator(std::uint64_t capture_epoch_ms,
                             IqDemodulatorConfig config)
    : capture_epoch_ms_(capture_epoch_ms), config_(config) {
    if (!std::isfinite(config_.minimum_pulse_power) || config_.minimum_pulse_power < 0.0F) {
        config_.minimum_pulse_power = 0.01F;
    }
    if (!std::isfinite(config_.minimum_preamble_to_gap_ratio) ||
        config_.minimum_preamble_to_gap_ratio < 1.0F) {
        config_.minimum_preamble_to_gap_ratio = 3.0F;
    }
    if (!std::isfinite(config_.minimum_data_pulse_power) || config_.minimum_data_pulse_power < 0.0F) {
        config_.minimum_data_pulse_power = 0.01F;
    }
}

std::vector<DecodedIqFrame> IqDemodulator::processBlock(
    const std::vector<IqSample>& samples,
    std::uint64_t first_sample_index) {
    std::vector<DecodedIqFrame> decoded;
    if (samples.empty()) {
        return decoded;
    }
    if (std::any_of(samples.begin(), samples.end(), [](const IqSample& sample) {
            return !std::isfinite(sample.i) || !std::isfinite(sample.q);
        })) {
        reset();
        return decoded;
    }
    const auto sample_count = static_cast<std::uint64_t>(samples.size());
    if (sample_count > std::numeric_limits<std::uint64_t>::max() - first_sample_index) {
        reset();
        return decoded;
    }

    const bool index_overflow = has_pending_index_ &&
        pending_samples_.size() > std::numeric_limits<std::uint64_t>::max() - pending_first_sample_index_;
    const auto expected_index = index_overflow
        ? std::numeric_limits<std::uint64_t>::max()
        : pending_first_sample_index_ + static_cast<std::uint64_t>(pending_samples_.size());
    if (!has_pending_index_ || index_overflow || first_sample_index != expected_index) {
        pending_samples_.clear();
        pending_first_sample_index_ = first_sample_index;
        has_pending_index_ = true;
    }
    pending_samples_.insert(pending_samples_.end(), samples.begin(), samples.end());

    std::size_t offset = 0;
    while (pending_samples_.size() - offset >= kDf17FrameSamples) {
        if (!hasPreamble(pending_samples_, offset, config_)) {
            ++offset;
            continue;
        }
        incrementSaturated(statistics_.preamble_candidates);

        bool valid_data = false;
        const auto frame = sliceDf17(pending_samples_, offset,
                                     config_.minimum_data_pulse_power, valid_data);
        const auto absolute_sample_index = pending_first_sample_index_ + offset;
        if (valid_data) {
            incrementSaturated(statistics_.frame_candidates);
            const auto received_at_ms = timestampForSample(capture_epoch_ms_, absolute_sample_index);
            auto message = decodeDf17(frame, received_at_ms);
            if (message) {
                incrementSaturated(statistics_.crc_valid_df17_frames);
                decoded.push_back(DecodedIqFrame{absolute_sample_index, std::move(*message)});
                offset += kDf17FrameSamples;
                continue;
            }
        }
        ++offset;
    }

    const auto unprocessed_tail_start = pending_samples_.size() > kDf17FrameSamples - 1U
        ? pending_samples_.size() - (kDf17FrameSamples - 1U)
        : 0U;
    // Drop every complete frame already consumed above, while retaining only
    // the suffix whose possible preamble/frame could not yet be fully tested.
    const auto discard_count = std::max(offset, unprocessed_tail_start);
    if (discard_count != 0U) {
        pending_samples_.erase(pending_samples_.begin(),
                               pending_samples_.begin() + static_cast<std::ptrdiff_t>(discard_count));
        pending_first_sample_index_ += static_cast<std::uint64_t>(discard_count);
    }
    return decoded;
}

const IqDemodulatorStatistics& IqDemodulator::statistics() const noexcept {
    return statistics_;
}

void IqDemodulator::reset() noexcept {
    pending_samples_.clear();
    pending_first_sample_index_ = 0;
    has_pending_index_ = false;
}

} // namespace openadsb
