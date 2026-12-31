#pragma once

#include "openadsb/sdr/ISdrDevice.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

namespace openadsb::sdr::rtltcp {
class Client;
}

namespace openadsb::sdr {

class RtlTcpDevice final : public ISdrDevice {
public:
    explicit RtlTcpDevice(std::string host = "127.0.0.1", std::uint16_t port = 1234);
    ~RtlTcpDevice() override;

    RtlTcpDevice(const RtlTcpDevice&) = delete;
    RtlTcpDevice& operator=(const RtlTcpDevice&) = delete;

    DeviceInfo getDeviceInfo() const override;
    Result open() override;
    void close() noexcept override;
    Result configure(const DeviceConfig& config) override;
    Result setFrequency(std::uint64_t frequency_hz) override;
    Result setSampleRate(std::uint32_t sample_rate_hz) override;
    Result setGain(std::optional<double> gain_db) override;
    Result setAgc(bool enabled) override;
    Result start() override;
    Result stop() override;
    Result readSamples(SampleBlock& output, std::size_t max_samples) override;
    DeviceStatus getStatus() const noexcept override;

private:
    Result configureClient(rtltcp::Client& client, const DeviceConfig& config) const;
    Result applyConfigurationLocked(const DeviceConfig& config);
    std::shared_ptr<rtltcp::Client> clientSnapshot() const;

    const std::string host_;
    const std::uint16_t port_;
    mutable std::mutex client_mutex_;
    std::mutex control_mutex_;
    std::mutex io_mutex_;
    std::shared_ptr<rtltcp::Client> client_;
    std::optional<DeviceConfig> config_;
    std::atomic<DeviceStatus> status_{DeviceStatus::Closed};
};

} // namespace openadsb::sdr
