#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace openadsb::sdr::rtltcp {

struct DongleInfo {
    std::uint32_t tuner_type{};
    std::uint32_t tuner_gain_count{};
};

enum class Status {
    Ok,
    Timeout,
    Disconnected,
    Cancelled,
    NotConnected,
    InvalidArgument,
    ProtocolError,
    IoError,
};

struct Result {
    Status status{Status::Ok};
    std::string message;

    [[nodiscard]] bool ok() const noexcept { return status == Status::Ok; }
};

// Small synchronous rtl_tcp protocol client. All methods except requestStop()
// must be called by one worker thread; requestStop() is safe from a control thread.
// The caller owns the ReceiverPipeline and must not process it concurrently.
class Client final {
public:
    static constexpr std::size_t kMaxIqBytesPerRead = 64U * 1024U;
    static constexpr std::chrono::seconds kMaxOperationTimeout{30};

    Client();
    ~Client();
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    // Defaults to loopback and rtl_tcp's conventional port. A non-loopback host
    // must be selected explicitly by the caller.
    Result connect(const std::string& host = "127.0.0.1",
                   std::uint16_t port = 1234,
                   std::chrono::milliseconds header_timeout = std::chrono::seconds(3));

    // Sends center frequency, sample rate, tuner gain mode, optional manual
    // tuner gain (tenths of dB), and RTL2832 AGC mode. With tuner AGC off,
    // an explicit manual gain is required; rtl_tcp has no ACK.
    Result configure(std::uint32_t center_frequency_hz,
                     std::uint32_t sample_rate_hz,
                     bool tuner_agc_enabled,
                     std::optional<std::int32_t> manual_gain_tenths_db,
                     bool rtl_agc_enabled);

    // Returns only complete I/Q byte pairs. max_bytes must be even and <= 64 KiB.
    // A one-byte TCP fragment is retained for the next call. Timeout is bounded.
    Result readIq(std::vector<std::uint8_t>& output,
                  std::size_t max_bytes,
                  std::chrono::milliseconds timeout = std::chrono::milliseconds(100));

    void requestStop() noexcept;
    void close() noexcept;
    [[nodiscard]] bool connected() const noexcept;
    [[nodiscard]] std::optional<DongleInfo> dongleInfo() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace openadsb::sdr::rtltcp
