#include "openadsb/receiver_pipeline.hpp"
#include "openadsb/sdr/RtlTcpClient.hpp"

#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr std::uint64_t kMaximumCaptureBytes = 32ULL * 1024ULL * 1024ULL;
constexpr std::size_t kIqBlockBytes = openadsb::sdr::rtltcp::Client::kMaxIqBytesPerRead;

struct Counters {
    std::uint64_t accepted_blocks{};
    std::uint64_t processed_samples{};
    std::uint64_t decoded_messages{};
};

bool parseUnsigned(const char* text, unsigned long minimum, unsigned long maximum,
                   unsigned long& value) {
    try {
        std::size_t parsed = 0;
        const auto candidate = std::stoul(text, &parsed, 10);
        if (parsed != std::string(text).size() || candidate < minimum || candidate > maximum) return false;
        value = candidate;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool feedBlock(openadsb::ReceiverPipeline& pipeline,
               const std::vector<std::uint8_t>& iq,
               std::uint64_t& sample_index,
               Counters& counters) {
    if (iq.empty() || (iq.size() % 2U) != 0U ||
        iq.size() / 2U > std::numeric_limits<std::uint64_t>::max() - sample_index) {
        return false;
    }
    const auto block = pipeline.processUnsigned8BitIqBlock(iq, sample_index);
    if (block.input_status != openadsb::IqInputStatus::Accepted) return false;
    ++counters.accepted_blocks;
    const auto samples = static_cast<std::uint64_t>(iq.size() / 2U);
    sample_index += samples;
    counters.processed_samples += samples;
    counters.decoded_messages += static_cast<std::uint64_t>(block.frames.size());
    return true;
}

void printStatistics(const char* mode,
                     const openadsb::ReceiverPipeline& pipeline,
                     const Counters& counters,
                     bool disconnected = false,
                     bool capture_limit_reached = false) {
    const auto& statistics = pipeline.demodulatorStatistics();
    std::cout << "mode=" << mode
              << " accepted_iq_blocks=" << counters.accepted_blocks
              << " processed_iq_samples=" << counters.processed_samples
              << " preamble_candidates=" << statistics.preamble_candidates
              << " candidate_frames=" << statistics.frame_candidates
              << " crc_valid_df17_frames=" << statistics.crc_valid_df17_frames
              << " decoded_messages=" << counters.decoded_messages
              << " tracked_aircraft=" << pipeline.aircraftSnapshot().size()
              << " disconnected=" << (disconnected ? "yes" : "no")
              << " capture_limit_reached=" << (capture_limit_reached ? "yes" : "no")
              << '\n';
}

int replayIqFile(const std::filesystem::path& path) {
    std::error_code file_error;
    const auto file_size = std::filesystem::file_size(path, file_error);
    if (file_error || file_size > kMaximumCaptureBytes || (file_size % 2U) != 0U) {
        std::cerr << "REPLAY_REJECTED: file must be readable, even-sized and no larger than 32 MiB\n";
        return 8;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "REPLAY_OPEN_FAILED: " << path.string() << '\n';
        return 8;
    }

    openadsb::ReceiverPipeline pipeline;
    Counters counters;
    std::uint64_t sample_index = 0;
    std::uint64_t remaining = file_size;
    while (remaining > 0U) {
        const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, kIqBlockBytes));
        std::vector<std::uint8_t> block(count);
        input.read(reinterpret_cast<char*>(block.data()), static_cast<std::streamsize>(count));
        if (input.gcount() != static_cast<std::streamsize>(count)) {
            std::cerr << "REPLAY_READ_FAILED: capture changed or ended before its reported size\n";
            return 9;
        }
        if (!feedBlock(pipeline, block, sample_index, counters)) {
            std::cerr << "REPLAY_CORE_REJECTED_BLOCK\n";
            return 10;
        }
        remaining -= count;
    }
    printStatistics("replay_u8iq", pipeline, counters);
    return counters.accepted_blocks > 0U ? 0 : 11;
}

int runLiveProbe(std::uint16_t port,
                 unsigned long duration_seconds,
                 const std::optional<std::filesystem::path>& capture_directory) {
    if (capture_directory) {
        std::error_code exists_error;
        if (std::filesystem::exists(*capture_directory, exists_error) || exists_error) {
            std::cerr << "CAPTURE_PATH_REJECTED: capture directory must not already exist\n";
            return 12;
        }
    }

    openadsb::sdr::rtltcp::Client client;
    auto result = client.connect("127.0.0.1", port);
    if (!result.ok()) {
        std::cerr << "CONNECT_FAILED: " << result.message << '\n';
        return 3;
    }
    const auto header = client.dongleInfo();
    std::cout << "connected=127.0.0.1:" << port;
    if (header) {
        std::cout << " tuner_type=" << header->tuner_type
                  << " tuner_gain_count=" << header->tuner_gain_count;
    }
    std::cout << '\n';

    result = client.configure(1090000000U, 2000000U, true, std::nullopt, true);
    if (!result.ok()) {
        std::cerr << "CONFIGURE_SEND_FAILED: " << result.message << '\n';
        client.close();
        return 4;
    }
    std::cout << "settings_sent=frequency:1090000000,sample_rate:2000000,tuner_agc:on,rtl_agc:on;"
                 "server_ack=unavailable\n";

    std::filesystem::path capture_path;
    std::ofstream capture_file;
    if (capture_directory) {
        std::error_code create_error;
        if (!std::filesystem::create_directory(*capture_directory, create_error) || create_error) {
            std::cerr << "CAPTURE_CREATE_FAILED: directory was not created exclusively\n";
            client.close();
            return 12;
        }
        capture_path = *capture_directory / "samples.u8iq";
        capture_file.open(capture_path, std::ios::binary | std::ios::out);
        if (!capture_file) {
            std::cerr << "CAPTURE_OPEN_FAILED: " << capture_path.string() << '\n';
            client.close();
            return 13;
        }
    }

    const auto epoch_ms = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    openadsb::ReceiverPipeline pipeline(epoch_ms);
    Counters counters;
    std::uint64_t sample_index = 0;
    std::uint64_t capture_bytes = 0;
    bool disconnected = false;
    bool capture_limit_reached = false;
    bool capture_write_failed = false;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(duration_seconds);
    while (std::chrono::steady_clock::now() < deadline) {
        auto read_limit = kIqBlockBytes;
        if (capture_directory) {
            const auto remaining = kMaximumCaptureBytes - capture_bytes;
            read_limit = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, kIqBlockBytes));
            read_limit &= ~std::size_t{1};
            if (read_limit < 2U) {
                capture_limit_reached = true;
                break;
            }
        }
        std::vector<std::uint8_t> iq;
        result = client.readIq(iq, read_limit, std::chrono::milliseconds(100));
        if (result.status == openadsb::sdr::rtltcp::Status::Timeout) continue;
        if (result.status == openadsb::sdr::rtltcp::Status::Disconnected) {
            disconnected = true;
            pipeline.resetStream();
            break;
        }
        if (!result.ok()) {
            std::cerr << "STREAM_FAILED: " << result.message << '\n';
            client.close();
            return 5;
        }
        if (capture_directory) {
            capture_file.write(reinterpret_cast<const char*>(iq.data()),
                               static_cast<std::streamsize>(iq.size()));
            if (!capture_file) {
                capture_write_failed = true;
                break;
            }
            capture_bytes += static_cast<std::uint64_t>(iq.size());
        }
        if (!feedBlock(pipeline, iq, sample_index, counters)) {
            std::cerr << "CORE_REJECTED_IQ_BLOCK\n";
            client.close();
            return 6;
        }
    }
    client.close();

    if (capture_directory) {
        capture_file.flush();
        capture_write_failed = capture_write_failed || !capture_file;
        capture_file.close();
        std::ofstream metadata(*capture_directory / "capture-info.txt", std::ios::out);
        if (metadata) {
            metadata << "format=interleaved_unsigned_u8_iq\n"
                     << "sample_rate_hz=2000000\n"
                     << "center_frequency_hz=1090000000\n"
                     << "sample_count=" << counters.processed_samples << '\n'
                     << "byte_count=" << capture_bytes << '\n'
                     << "capture_limit_bytes=" << kMaximumCaptureBytes << '\n';
        }
        std::cout << "capture_file=" << capture_path.string()
                  << " capture_bytes=" << capture_bytes << '\n';
    }
    printStatistics("live_rtl_tcp", pipeline, counters, disconnected, capture_limit_reached);
    if (capture_write_failed) {
        std::cerr << "CAPTURE_WRITE_FAILED: partial capture was retained for inspection\n";
        return 14;
    }
    return counters.accepted_blocks > 0U ? 0 : 7;
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--replay-u8iq") {
        return replayIqFile(argv[2]);
    }
    const bool live_without_capture = argc == 4 && std::string(argv[1]) == "--connect-loopback";
    const bool live_with_capture = argc == 6 && std::string(argv[1]) == "--connect-loopback" &&
                                   std::string(argv[4]) == "--capture-dir";
    if (!live_without_capture && !live_with_capture) {
        std::cerr << "Usage:\n"
                  << "  openadsb_rtl_tcp_probe --connect-loopback <port> <duration-seconds> "
                     "[--capture-dir <new-directory>]\n"
                  << "  openadsb_rtl_tcp_probe --replay-u8iq <raw-u8iq-file>\n"
                  << "Live mode connects only to 127.0.0.1; it never starts rtl_tcp itself.\n"
                  << "Captures are raw interleaved U8 I/Q, limited to 32 MiB, and never overwrite an existing directory.\n";
        return 2;
    }
    unsigned long port_value = 0;
    unsigned long duration_seconds = 0;
    if (!parseUnsigned(argv[2], 1UL, 65535UL, port_value) ||
        !parseUnsigned(argv[3], 1UL, 60UL, duration_seconds)) {
        std::cerr << "Port must be 1..65535 and duration must be 1..60 seconds.\n";
        return 2;
    }
    std::optional<std::filesystem::path> capture_directory;
    if (live_with_capture) capture_directory = std::filesystem::path(argv[5]);
    return runLiveProbe(static_cast<std::uint16_t>(port_value), duration_seconds, capture_directory);
}
