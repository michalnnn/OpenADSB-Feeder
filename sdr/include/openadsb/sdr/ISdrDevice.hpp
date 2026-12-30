#pragma once

#include <complex>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace openadsb::sdr {

struct DeviceInfo {
    std::string id;
    std::string name;
    std::string manufacturer;
    std::optional<std::string> serial_number;
};

struct DeviceConfig {
    std::uint64_t center_frequency_hz{};
    std::uint32_t sample_rate_hz{};
    std::optional<double> gain_db;
    bool agc_enabled{false};
};

struct SampleBlock {
    std::vector<std::complex<float>> samples;
    std::uint64_t monotonic_timestamp_ns{};
    bool overrun{false};
};

enum class DeviceStatus {
    Closed,
    Open,
    Streaming,
    Error,
};

enum class ErrorCode {
    None,
    InvalidState,
    DeviceNotFound,
    PermissionDenied,
    UnsupportedConfiguration,
    IoError,
    Cancelled,
};

struct Result {
    ErrorCode error{ErrorCode::None};
    std::string message;

    [[nodiscard]] bool ok() const noexcept { return error == ErrorCode::None; }
};

// Contract only. Implementations must serialize control calls, define the
// blocking behavior of readSamples, and ensure stop/close release a pending read.
class ISdrDevice {
public:
    virtual ~ISdrDevice() = default;

    virtual DeviceInfo getDeviceInfo() const = 0;
    virtual Result open() = 0;
    virtual void close() noexcept = 0;
    virtual Result configure(const DeviceConfig& config) = 0;
    virtual Result setFrequency(std::uint64_t frequency_hz) = 0;
    virtual Result setSampleRate(std::uint32_t sample_rate_hz) = 0;
    virtual Result setGain(std::optional<double> gain_db) = 0;
    virtual Result setAgc(bool enabled) = 0;
    virtual Result start() = 0;
    virtual Result stop() = 0;
    virtual Result readSamples(SampleBlock& output, std::size_t max_samples) = 0;
    virtual DeviceStatus getStatus() const noexcept = 0;
};

// Enumerates only devices the platform adapter can access; Android adapters
// must honor the Android USB permission grant before opening a device.
class ISdrBackend {
public:
    virtual ~ISdrBackend() = default;

    virtual std::vector<DeviceInfo> enumerateDevices() = 0;
    virtual std::unique_ptr<ISdrDevice> createDevice(const std::string& device_id) = 0;
};

} // namespace openadsb::sdr
