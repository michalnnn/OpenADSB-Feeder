#include "openadsb/sdr/RtlTcpClient.hpp"
#include "openadsb/sdr/RtlTcpDevice.hpp"
#include "openadsb/receiver_pipeline.hpp"
#include "native_receiver_session.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using TestSocket = SOCKET;
using SocketAddressLength = int;
constexpr TestSocket kInvalidTestSocket = INVALID_SOCKET;
void closeTestSocket(TestSocket socket) { if (socket != kInvalidTestSocket) closesocket(socket); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>
using TestSocket = int;
using SocketAddressLength = socklen_t;
constexpr TestSocket kInvalidTestSocket = -1;
void closeTestSocket(TestSocket socket) { if (socket != kInvalidTestSocket) ::close(socket); }
#endif

namespace {

int failures = 0;

using openadsb::sdr::DeviceConfig;
using openadsb::sdr::DeviceStatus;
using openadsb::sdr::ErrorCode;
using openadsb::sdr::RtlTcpDevice;
using openadsb::sdr::Result;
using openadsb::sdr::SampleBlock;

void expect(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

bool sendAll(TestSocket socket, const std::uint8_t* bytes, std::size_t count) {
    std::size_t sent_total = 0;
    while (sent_total < count) {
#ifdef _WIN32
        const int sent = send(socket, reinterpret_cast<const char*>(bytes + sent_total),
                              static_cast<int>(count - sent_total), 0);
#else
        const auto sent = send(socket, bytes + sent_total, count - sent_total, 0);
#endif
        if (sent <= 0) return false;
        sent_total += static_cast<std::size_t>(sent);
    }
    return true;
}

bool receiveExact(TestSocket socket, std::uint8_t* bytes, std::size_t count) {
    std::size_t received_total = 0;
    while (received_total < count) {
#ifdef _WIN32
        const int received = recv(socket, reinterpret_cast<char*>(bytes + received_total),
                                  static_cast<int>(count - received_total), 0);
#else
        const auto received = recv(socket, bytes + received_total, count - received_total, 0);
#endif
        if (received <= 0) return false;
        received_total += static_cast<std::size_t>(received);
    }
    return true;
}

int receiveOneByteWithin(TestSocket socket, std::chrono::milliseconds timeout) {
    fd_set read_set;
    FD_ZERO(&read_set);
    FD_SET(socket, &read_set);
    timeval wait{};
    wait.tv_sec = static_cast<long>(timeout.count() / 1000);
    wait.tv_usec = static_cast<long>((timeout.count() % 1000) * 1000);
#ifdef _WIN32
    const int ready = select(0, &read_set, nullptr, nullptr, &wait);
#else
    const int ready = select(socket + 1, &read_set, nullptr, nullptr, &wait);
#endif
    if (ready <= 0) return 0;
    std::uint8_t byte{};
#ifdef _WIN32
    return recv(socket, reinterpret_cast<char*>(&byte), 1, 0);
#else
    return static_cast<int>(recv(socket, &byte, 1, 0));
#endif
}
void sendFragments(TestSocket socket, const std::uint8_t* bytes, std::size_t count) {
    constexpr std::array<std::size_t, 6> fragment_sizes{1U, 3U, 2U, 7U, 5U, 11U};
    std::size_t offset = 0;
    std::size_t fragment_index = 0;
    while (offset < count) {
        const auto fragment = std::min(fragment_sizes[fragment_index % fragment_sizes.size()], count - offset);
        if (!sendAll(socket, bytes + offset, fragment)) return;
        offset += fragment;
        ++fragment_index;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

class FakeRtlTcpServer final {
public:
    FakeRtlTcpServer() {
#ifdef _WIN32
        WSADATA data{};
        winsock_started_ = WSAStartup(MAKEWORD(2, 2), &data) == 0;
        if (!winsock_started_) return;
#endif
        listener_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listener_ == kInvalidTestSocket) return;
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = 0;
        const auto address_size = static_cast<SocketAddressLength>(sizeof(address));
        if (bind(listener_, reinterpret_cast<const sockaddr*>(&address), address_size) != 0 ||
            listen(listener_, 1) != 0) {
            closeTestSocket(listener_);
            listener_ = kInvalidTestSocket;
            return;
        }
        SocketAddressLength address_length = static_cast<SocketAddressLength>(sizeof(address));
        if (getsockname(listener_, reinterpret_cast<sockaddr*>(&address), &address_length) != 0) {
            closeTestSocket(listener_);
            listener_ = kInvalidTestSocket;
            return;
        }
        port_ = ntohs(address.sin_port);
    }

    ~FakeRtlTcpServer() {
        join();
        closeTestSocket(listener_);
#ifdef _WIN32
        if (winsock_started_) WSACleanup();
#endif
    }

    [[nodiscard]] bool ready() const noexcept { return listener_ != kInvalidTestSocket; }
    [[nodiscard]] std::uint16_t port() const noexcept { return port_; }

    template <typename Function>
    void start(Function function) {
        worker_ = std::thread([this, function = std::move(function)]() mutable {
            fd_set accept_set;
            FD_ZERO(&accept_set);
            FD_SET(listener_, &accept_set);
            timeval accept_timeout{};
            accept_timeout.tv_sec = 5;
#ifdef _WIN32
            const int ready = select(0, &accept_set, nullptr, nullptr, &accept_timeout);
#else
            const int ready = select(listener_ + 1, &accept_set, nullptr, nullptr, &accept_timeout);
#endif
            if (ready <= 0) return;
            sockaddr_in client_address{};
            SocketAddressLength address_length = static_cast<SocketAddressLength>(sizeof(client_address));
            const auto client = accept(listener_, reinterpret_cast<sockaddr*>(&client_address), &address_length);
            if (client == kInvalidTestSocket) return;
            function(client);
#ifdef _WIN32
            shutdown(client, SD_BOTH);
#else
            shutdown(client, SHUT_RDWR);
#endif
            closeTestSocket(client);
        });
    }

    void join() {
        if (worker_.joinable()) worker_.join();
    }

private:
    TestSocket listener_{kInvalidTestSocket};
    std::uint16_t port_{};
    std::thread worker_;
#ifdef _WIN32
    bool winsock_started_{false};
#endif
};

std::array<std::uint8_t, 12> validHeader() {
    return {'R', 'T', 'L', '0', 0U, 0U, 0U, 4U, 0U, 0U, 0U, 29U};
}

void sendHeader(TestSocket socket, bool valid = true) {
    auto header = validHeader();
    if (!valid) header[0] = 'X';
    sendFragments(socket, header.data(), header.size());
}

std::uint32_t readParameter(const std::array<std::uint8_t, 5>& command) {
    return (static_cast<std::uint32_t>(command[1]) << 24U) |
           (static_cast<std::uint32_t>(command[2]) << 16U) |
           (static_cast<std::uint32_t>(command[3]) << 8U) |
           static_cast<std::uint32_t>(command[4]);
}

std::vector<std::uint8_t> modulateIdentificationFrame() {
    const std::array<std::uint8_t, 14> frame{
        0x8D, 0x48, 0x40, 0xD6, 0x20, 0x2C, 0xC3,
        0x71, 0xC3, 0x2C, 0xE0, 0x57, 0x60, 0x98,
    };
    std::vector<std::uint8_t> iq(480U, 128U);
    constexpr float amplitude = 0.7F;
    for (const auto slot : std::array<std::size_t, 4>{0U, 2U, 7U, 9U}) {
        iq[slot * 2U] = static_cast<std::uint8_t>(amplitude * 128.0F + 128.0F);
    }
    for (std::size_t bit = 0; bit < 112U; ++bit) {
        const auto value = (frame[bit / 8U] >> (7U - bit % 8U)) & 1U;
        const auto sample_index = 16U + bit * 2U + (value == 0U ? 1U : 0U);
        iq[sample_index * 2U] = static_cast<std::uint8_t>(amplitude * 128.0F + 128.0F);
    }
    return iq;
}

void testStreamAndCoreForwarding() {
    FakeRtlTcpServer server;
    expect(server.ready(), "loopback fake server binds an ephemeral port");
    if (!server.ready()) return;
    const auto iq = modulateIdentificationFrame();
    std::atomic<bool> commands_valid{true};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 25> command_bytes{};
        if (!receiveExact(socket, command_bytes.data(), command_bytes.size())) {
            commands_valid.store(false);
            return;
        }
        constexpr std::array<std::uint8_t, 5> expected_ids{0x01U, 0x02U, 0x03U, 0x04U, 0x08U};
        constexpr std::array<std::uint32_t, 5> expected_values{1090000000U, 2000000U, 1U, 234U, 1U};
        for (std::size_t index = 0; index < expected_ids.size(); ++index) {
            std::array<std::uint8_t, 5> command{};
            std::copy_n(command_bytes.data() + index * command.size(), command.size(), command.data());
            if (command[0] != expected_ids[index] || readParameter(command) != expected_values[index]) {
                commands_valid.store(false);
            }
        }
        sendFragments(socket, iq.data(), iq.size());
    });

    openadsb::sdr::rtltcp::Client client;
    auto result = client.connect("127.0.0.1", server.port());
    expect(result.ok(), "client accepts a fragmented valid rtl_tcp header");
    const auto info = client.dongleInfo();
    expect(info && info->tuner_type == 4U && info->tuner_gain_count == 29U,
           "client decodes tuner type and gain count as big-endian fields");
    const auto agc_with_manual_gain = client.configure(1090000000U, 2000000U, true, 234, true);
    const auto manual_without_gain = client.configure(1090000000U, 2000000U, false, std::nullopt, true);
    expect(agc_with_manual_gain.status == openadsb::sdr::rtltcp::Status::InvalidArgument &&
               manual_without_gain.status == openadsb::sdr::rtltcp::Status::InvalidArgument,
           "client rejects both ambiguous tuner AGC/manual-gain combinations");
    result = client.configure(1090000000U, 2000000U, false, 234, true);
    expect(result.ok(), "client sends frequency, sample rate, manual gain and RTL AGC commands");
    std::vector<std::uint8_t> rejected_iq;
    bool invalid_limits_rejected = true;
    for (const auto limit : std::array<std::size_t, 4>{0U, 1U, 3U, 65538U}) {
        invalid_limits_rejected =
            invalid_limits_rejected &&
            client.readIq(rejected_iq, limit).status == openadsb::sdr::rtltcp::Status::InvalidArgument;
    }
    expect(invalid_limits_rejected,
           "client rejects zero, tiny, odd and larger-than-64-KiB read limits");
    expect(client.readIq(rejected_iq, 2U, std::chrono::seconds(31)).status ==
               openadsb::sdr::rtltcp::Status::InvalidArgument,
           "client rejects a read timeout above its 30-second bound");

    openadsb::ReceiverPipeline pipeline(1000U);
    std::uint64_t sample_index = 0;
    unsigned int read_blocks = 0;
    unsigned int decoded_frames = 0;
    while (sample_index < 240U) {
        std::vector<std::uint8_t> block;
        result = client.readIq(block, 120U, std::chrono::seconds(2));
        if (!result.ok()) break;
        const auto core_result = pipeline.processUnsigned8BitIqBlock(block, sample_index);
        if (core_result.input_status != openadsb::IqInputStatus::Accepted) {
            result = {openadsb::sdr::rtltcp::Status::ProtocolError, "core rejected complete TCP IQ pairs"};
            break;
        }
        decoded_frames += static_cast<unsigned int>(core_result.frames.size());
        sample_index += static_cast<std::uint64_t>(block.size() / 2U);
        ++read_blocks;
    }
    expect(result.ok() && sample_index == 240U,
           "client reads complete unsigned I/Q pairs from fragmented TCP writes");
    expect(read_blocks > 1U, "more than one bounded TCP block is passed to the core");
    const auto aircraft = pipeline.aircraftSnapshot();
    expect(aircraft.size() == 1U && aircraft.front().icao_address == 0x4840D6U &&
               aircraft.front().callsign == std::optional<std::string>{"KLM1023"},
           "TCP IQ blocks reach the existing core and produce the expected DF17 callsign");
    expect(decoded_frames == 1U, "TCP IQ reaches the core as exactly one CRC-valid DF17 frame");
    expect(commands_valid.load(), "server observes exact five-byte network-order command messages");
    std::vector<std::uint8_t> trailing_iq;
    result = client.readIq(trailing_iq, 120U, std::chrono::seconds(2));
    expect(result.status == openadsb::sdr::rtltcp::Status::Disconnected,
           "client reports peer disconnect after the finite IQ stream");
    client.close();
    server.join();
}

void testInvalidAndEmptyStreams() {
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "invalid-header fake server is available");
        if (!server.ready()) return;
        server.start([](TestSocket socket) { sendHeader(socket, false); });
        openadsb::sdr::rtltcp::Client client;
        const auto result = client.connect("127.0.0.1", server.port());
        expect(result.status == openadsb::sdr::rtltcp::Status::ProtocolError,
               "client rejects a non-RTL0 identification header");
        server.join();
    }
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "truncated-header fake server is available");
        if (!server.ready()) return;
        server.start([](TestSocket socket) {
            const std::array<std::uint8_t, 4> partial{'R', 'T', 'L', '0'};
            sendFragments(socket, partial.data(), partial.size());
        });
        openadsb::sdr::rtltcp::Client client;
        const auto result = client.connect("127.0.0.1", server.port());
        expect(result.status == openadsb::sdr::rtltcp::Status::Disconnected,
               "client rejects a connection closed before the 12-byte header is complete");
        server.join();
    }
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "empty-stream fake server is available");
        if (!server.ready()) return;
        server.start([](TestSocket socket) { sendHeader(socket); });
        openadsb::sdr::rtltcp::Client client;
        auto result = client.connect("127.0.0.1", server.port());
        expect(result.ok(), "client connects before an empty stream closes");
        std::vector<std::uint8_t> iq;
        result = client.readIq(iq, 64U, std::chrono::seconds(2));
        expect(result.status == openadsb::sdr::rtltcp::Status::Disconnected && iq.empty(),
               "client reports an empty stream as a clean disconnect");
        server.join();
    }
    {
        openadsb::sdr::rtltcp::Client client;
        std::vector<std::uint8_t> iq;
        const auto result = client.readIq(iq, 3U);
        expect(result.status == openadsb::sdr::rtltcp::Status::NotConnected,
               "client rejects reads before connect");
    }
}

void testDisconnectReconnectAndStop() {
    openadsb::sdr::rtltcp::Client client;
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "first reconnect fake server is available");
        if (!server.ready()) return;
        server.start([](TestSocket socket) {
            sendHeader(socket);
            const std::array<std::uint8_t, 1> partial{0x80U};
            sendFragments(socket, partial.data(), partial.size());
        });
        auto result = client.connect("127.0.0.1", server.port());
        expect(result.ok(), "client establishes initial connection");
        std::vector<std::uint8_t> iq;
        result = client.readIq(iq, 64U, std::chrono::seconds(2));
        expect(result.status == openadsb::sdr::rtltcp::Status::Disconnected,
               "disconnect with a dangling I byte does not emit a partial I/Q sample");
        server.join();
    }
    client.close();
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "client-close fake server is available");
        if (!server.ready()) return;
        std::atomic<bool> observed_eof{false};
        server.start([&](TestSocket socket) {
            sendHeader(socket);
            std::uint8_t byte{};
#ifdef _WIN32
            const int received = recv(socket, reinterpret_cast<char*>(&byte), 1, 0);
#else
            const auto received = recv(socket, &byte, 1, 0);
#endif
            observed_eof.store(received == 0);
        });
        const auto connected = client.connect("127.0.0.1", server.port());
        expect(connected.ok(), "client connects before explicit local close");
        client.close();
        server.join();
        expect(observed_eof.load(), "close releases the TCP session and peer observes EOF");
    }
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "second reconnect fake server is available");
        if (!server.ready()) return;
        server.start([](TestSocket socket) {
            sendHeader(socket);
            const std::array<std::uint8_t, 2> pair{0x80U, 0x7FU};
            sendFragments(socket, pair.data(), pair.size());
        });
        const auto result = client.connect("127.0.0.1", server.port());
        expect(result.ok(), "client reconnects after a disconnected session");
        std::vector<std::uint8_t> iq;
        const auto read_result = client.readIq(iq, 2U, std::chrono::seconds(2));
        expect(read_result.ok() && iq == std::vector<std::uint8_t>{0x80U, 0x7FU},
               "reconnected client receives a fresh complete I/Q pair");
        server.join();
    }
    client.close();
    {
        FakeRtlTcpServer server;
        expect(server.ready(), "stop fake server is available");
        if (!server.ready()) return;
        server.start([](TestSocket socket) {
            sendHeader(socket);
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        });
        const auto connected = client.connect("127.0.0.1", server.port());
        expect(connected.ok(), "client connects before stop cancellation test");
        openadsb::sdr::rtltcp::Result read_result;
        std::thread reader([&] {
            std::vector<std::uint8_t> iq;
            read_result = client.readIq(iq, 64U, std::chrono::seconds(2));
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        client.requestStop();
        reader.join();
        expect(read_result.status == openadsb::sdr::rtltcp::Status::Cancelled,
               "requestStop cancels a bounded pending read without closing from another thread");
        client.close();
        server.join();
    }
}

void testRtlTcpDeviceLifecycleAndCoreForwarding() {
    FakeRtlTcpServer server;
    expect(server.ready(), "rtl_tcp device lifecycle server is available");
    if (!server.ready()) return;
    const auto iq = modulateIdentificationFrame();
    std::atomic<bool> configuration_valid{true};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) {
            configuration_valid.store(false);
            return;
        }
        constexpr std::array<std::uint8_t, 4> ids{0x01U, 0x02U, 0x03U, 0x08U};
        constexpr std::array<std::uint32_t, 4> values{1090000000U, 2000000U, 0U, 1U};
        for (std::size_t index = 0; index < ids.size(); ++index) {
            std::array<std::uint8_t, 5> command{};
            std::copy_n(commands.data() + index * command.size(), command.size(), command.data());
            if (command[0] != ids[index] || readParameter(command) != values[index]) {
                configuration_valid.store(false);
            }
        }
        sendFragments(socket, iq.data(), iq.size());
    });

    RtlTcpDevice device("127.0.0.1", server.port());
    expect(device.open().ok(), "rtl_tcp device opens a separate loopback server");
    expect(device.getStatus() == DeviceStatus::Open, "rtl_tcp device reports open before start");
    expect(device.configure(DeviceConfig{1090000000U, 2000000U, std::nullopt, true}).ok(),
           "rtl_tcp device configures frequency, rate and AGC");
    expect(device.start().ok(), "rtl_tcp device enters streaming state");

    std::vector<openadsb::IqSample> complete_samples;
    std::uint64_t timestamp = 0U;
    while (complete_samples.size() < 240U) {
        SampleBlock block;
        const auto read_result = device.readSamples(block, 240U - complete_samples.size());
        if (!read_result.ok() || block.samples.empty()) break;
        expect(block.overrun_status == openadsb::sdr::OverrunStatus::Unknown,
               "rtl_tcp does not claim that the network stream had no sample overrun");
        timestamp = block.monotonic_timestamp_ns;
        for (const auto& sample : block.samples) {
            complete_samples.push_back({sample.real(), sample.imag()});
        }
    }
    expect(complete_samples.size() == 240U, "rtl_tcp device exposes complete U8 IQ pairs");
    expect(timestamp > 0U, "rtl_tcp device supplies monotonic block timestamps");
    expect(!complete_samples.empty() &&
               std::abs(complete_samples[0].i - 0.6953125F) < 0.0001F &&
               std::abs(complete_samples[0].q) < 0.0001F,
           "rtl_tcp device converts unsigned I/Q bytes using the core scale");
    openadsb::ReceiverPipeline pipeline(1000U);
    const auto decoded = pipeline.processIqBlock(complete_samples, 0U);
    expect(decoded.frames.size() == 1U &&
               decoded.frames[0].tracker_status == openadsb::TrackerUpdateStatus::Accepted,
           "rtl_tcp device samples reach the shared core and produce a valid DF17");
    expect(configuration_valid.load(), "rtl_tcp device sends the expected command sequence");
    expect(device.stop().ok() && device.getStatus() == DeviceStatus::Open,
           "rtl_tcp device stops and returns to open state");
    server.join();

    std::atomic<bool> restarted_configuration_valid{false};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) return;
        std::array<std::uint8_t, 5> first_command{};
        std::copy_n(commands.data(), first_command.size(), first_command.data());
        restarted_configuration_valid.store(
            first_command[0] == 0x01U && readParameter(first_command) == 1090000000U);
        std::uint8_t byte{};
#ifdef _WIN32
        const int received = recv(socket, reinterpret_cast<char*>(&byte), 1, 0);
#else
        const auto received = recv(socket, &byte, 1, 0);
#endif
        if (received != 0) restarted_configuration_valid.store(false);
    });
    const auto restarted = device.start();
    expect(restarted.ok(), "rtl_tcp device reconnects on a repeated start");
    expect(device.getStatus() == DeviceStatus::Streaming,
           "rtl_tcp device returns to streaming after reconnect");
    expect(device.stop().ok(), "rtl_tcp device stops the reconnected stream");
    device.close();
    server.join();
    expect(restarted_configuration_valid.load(),
           "rtl_tcp device reapplies saved configuration after reconnect");
    expect(device.getStatus() == DeviceStatus::Closed,
           "rtl_tcp device close releases its session");
}

void testRtlTcpDeviceReconnectsAfterDisconnect() {
    FakeRtlTcpServer server;
    expect(server.ready(), "rtl_tcp recovery server is available");
    if (!server.ready()) return;
    server.start([](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        receiveExact(socket, commands.data(), commands.size());
    });

    RtlTcpDevice device("127.0.0.1", server.port());
    expect(device.open().ok(), "rtl_tcp recovery device opens");
    expect(device.configure(DeviceConfig{1090000000U, 2000000U, std::nullopt, true}).ok(),
           "rtl_tcp recovery device configures");
    expect(device.start().ok(), "rtl_tcp recovery device starts first connection");
    server.join();

    SampleBlock disconnected_samples;
    const auto disconnected = device.readSamples(disconnected_samples, 64U);
    expect(!disconnected.ok() && device.getStatus() == DeviceStatus::Error,
           "remote close moves the rtl_tcp device to error state");

    std::atomic<bool> reconnected_configuration_valid{false};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) return;
        std::array<std::uint8_t, 5> first_command{};
        std::copy_n(commands.data(), first_command.size(), first_command.data());
        reconnected_configuration_valid.store(
            first_command[0] == 0x01U && readParameter(first_command) == 1090000000U);
        std::uint8_t byte{};
#ifdef _WIN32
        const int received = recv(socket, reinterpret_cast<char*>(&byte), 1, 0);
#else
        const auto received = recv(socket, &byte, 1, 0);
#endif
        if (received != 0) reconnected_configuration_valid.store(false);
    });
    const auto restarted = device.start();
    expect(restarted.ok(), "rtl_tcp device reconnects after a stream disconnect");
    expect(device.getStatus() == DeviceStatus::Streaming,
           "rtl_tcp device returns to streaming after error recovery");
    expect(device.stop().ok(), "reconnected rtl_tcp stream stops cleanly");
    device.close();
    server.join();
    expect(reconnected_configuration_valid.load(),
           "rtl_tcp device reapplies saved configuration after a disconnect");
}
void expectRejectedDeviceConfiguration(const DeviceConfig& config, const char* description) {
    FakeRtlTcpServer server;
    expect(server.ready(), "invalid configuration server is available");
    if (!server.ready()) return;
    std::atomic<bool> unexpected_command{false};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        unexpected_command.store(receiveOneByteWithin(socket, std::chrono::milliseconds(1000)) > 0);
    });
    RtlTcpDevice device("127.0.0.1", server.port());
    expect(device.open().ok(), "device opens before invalid configuration check");
    const auto configured = device.configure(config);
    expect(configured.error == ErrorCode::UnsupportedConfiguration, description);
    device.close();
    server.join();
    expect(!unexpected_command.load(), "invalid device configuration sends no rtl_tcp commands");
}

void testRtlTcpDeviceGainAgcContract() {
    expectRejectedDeviceConfiguration(
        DeviceConfig{1090000000U, 2000000U, 12.3, true},
        "device rejects manual gain while AGC is enabled");
    expectRejectedDeviceConfiguration(
        DeviceConfig{1090000000U, 2000000U, std::nullopt, false},
        "device rejects disabled AGC without an explicit manual gain");
    expectRejectedDeviceConfiguration(
        DeviceConfig{1090000000U, 2000000U, std::numeric_limits<double>::quiet_NaN(), false},
        "device rejects non-finite manual gain");
    expectRejectedDeviceConfiguration(
        DeviceConfig{1090000000U, 2000000U, 1.0e100, false},
        "device rejects manual gain outside the rtl_tcp integer range");

    FakeRtlTcpServer server;
    expect(server.ready(), "manual gain server is available");
    if (!server.ready()) return;
    std::atomic<bool> commands_valid{true};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 25> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) {
            commands_valid.store(false);
            return;
        }
        constexpr std::array<std::uint8_t, 5> ids{0x01U, 0x02U, 0x03U, 0x04U, 0x08U};
        constexpr std::array<std::uint32_t, 5> values{1090000000U, 2000000U, 1U, 123U, 0U};
        for (std::size_t index = 0; index < ids.size(); ++index) {
            std::array<std::uint8_t, 5> command{};
            std::copy_n(commands.data() + index * command.size(), command.size(), command.data());
            if (command[0] != ids[index] || readParameter(command) != values[index]) {
                commands_valid.store(false);
            }
        }
        if (receiveOneByteWithin(socket, std::chrono::milliseconds(1000)) > 0) {
            commands_valid.store(false);
        }
    });
    RtlTcpDevice device("127.0.0.1", server.port());
    expect(device.open().ok(), "device opens before valid manual gain configuration");
    expect(device.configure(DeviceConfig{1090000000U, 2000000U, 12.3, false}).ok(),
           "device accepts explicit manual gain with AGC disabled");
    expect(device.setAgc(true).error == ErrorCode::UnsupportedConfiguration,
           "setAgc cannot silently retain an incompatible manual gain");
    expect(device.setGain(std::nullopt).error == ErrorCode::UnsupportedConfiguration,
           "setGain cannot leave manual mode without a gain value");
    device.close();
    server.join();
    expect(commands_valid.load(), "manual gain configuration sends only valid command bytes");
}
template <typename Predicate>
bool waitForNativeSession(openadsb::android_runtime::ReceiverSessionRegistry& registry,
                          std::uint64_t handle,
                          Predicate predicate,
                          std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto snapshot = registry.snapshot(handle);
        if (snapshot && predicate(*snapshot)) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}

void testNativeReceiverSessionHandlesAndPipeline() {
    using openadsb::android_runtime::ReceiverSessionPhase;
    using openadsb::android_runtime::ReceiverSessionRegistry;
    ReceiverSessionRegistry registry;
    std::string error;
    expect(!registry.snapshot(0U).has_value(), "native session registry rejects a zero handle snapshot");
    expect(!registry.stop(0U, error), "native session registry rejects stop for an invalid handle");
    expect(!registry.destroy(0U), "native session registry rejects destroy for an invalid handle");

    FakeRtlTcpServer server;
    expect(server.ready(), "native session fake rtl_tcp server is available");
    if (!server.ready()) return;
    const auto iq = modulateIdentificationFrame();
    std::atomic<bool> commands_received{false};
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) return;
        commands_received.store(true);
        sendFragments(socket, iq.data(), iq.size());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    });

    const auto handle = registry.create("127.0.0.1", server.port());
    expect(handle != 0U, "native session create returns an opaque nonzero handle");
    const DeviceConfig config{1090000000U, 2000000U, std::nullopt, true};
    expect(registry.configure(handle, config, error), "native session accepts a valid receiver configuration");
    expect(!registry.configure(handle, DeviceConfig{1090000000U, 2000000U, std::nullopt, false}, error),
           "native session rejects manual mode without gain before connecting");
    expect(registry.start(handle, error), "native session starts its worker");
    expect(registry.start(handle, error), "repeated native start is idempotent");
    const bool decoded = waitForNativeSession(registry, handle, [](const auto& snapshot) {
        return snapshot.phase == ReceiverSessionPhase::Streaming &&
               snapshot.processed_iq_samples >= 240U && snapshot.crc_valid_df17_frames >= 1U;
    }, std::chrono::seconds(3));
    expect(decoded, "native session forwards actual loopback IQ to ReceiverPipeline statistics");
    const auto snapshot = registry.snapshot(handle);
    expect(snapshot && snapshot->connected && snapshot->accepted_iq_blocks > 0U &&
               snapshot->candidate_frames > 0U && snapshot->decoded_messages > 0U &&
               snapshot->tracked_aircraft == 1U && snapshot->has_received_iq,
           "native snapshot exposes pipeline counters and tracked aircraft without exposing IQ buffers");
    const auto aircraft = registry.aircraftSnapshot(handle, 8U);
    expect(aircraft.size() == 1U && aircraft.front().icao_address == 0x4840D6U &&
               aircraft.front().callsign == std::optional<std::string>{"KLM1023"} &&
               aircraft.front().valid_message_count == 1U,
           "native aircraft snapshot exposes the real CRC-valid callsign and identity");
    expect(registry.aircraftSnapshot(handle, 0U).empty(),
           "native aircraft snapshot respects a zero-row display bound");
    expect(commands_received.load(), "native session configured the loopback rtl_tcp server");
    expect(registry.stop(handle, error), "native session stops and joins the worker");
    expect(registry.stop(handle, error), "repeated native stop is idempotent");
    const auto stopped = registry.snapshot(handle);
    expect(stopped && stopped->phase == ReceiverSessionPhase::Idle && !stopped->connected,
           "native stop publishes an idle disconnected state");
    expect(registry.destroy(handle), "native session destroy releases the handle");
    expect(!registry.destroy(handle) && !registry.start(handle, error) && !registry.snapshot(handle),
           "destroyed native handles cannot be reused");
    server.join();
}

void testNativeReceiverSessionReconnectsAfterDisconnect() {
    using openadsb::android_runtime::ReceiverSessionPhase;
    using openadsb::android_runtime::ReceiverSessionRegistry;
    FakeRtlTcpServer server;
    expect(server.ready(), "native reconnect fake rtl_tcp server is available");
    if (!server.ready()) return;
    server.start([](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        receiveExact(socket, commands.data(), commands.size());
    });
    ReceiverSessionRegistry registry;
    const auto handle = registry.create("127.0.0.1", server.port());
    std::string error;
    expect(registry.configure(handle, DeviceConfig{1090000000U, 2000000U, std::nullopt, true}, error),
           "native reconnect session configures before start");
    expect(registry.start(handle, error), "native reconnect session starts");
    server.join();
    const bool reconnecting = waitForNativeSession(registry, handle, [](const auto& snapshot) {
        return snapshot.phase == ReceiverSessionPhase::Reconnecting && !snapshot.last_error.empty();
    }, std::chrono::seconds(2));
    expect(reconnecting, "native session reports the real peer disconnect and reconnect state");

    const auto iq = modulateIdentificationFrame();
    server.start([&](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) return;
        sendFragments(socket, iq.data(), iq.size());
        std::this_thread::sleep_for(std::chrono::milliseconds(350));
    });
    const bool recovered = waitForNativeSession(registry, handle, [](const auto& snapshot) {
        return snapshot.phase == ReceiverSessionPhase::Streaming &&
               snapshot.crc_valid_df17_frames >= 1U && snapshot.last_error.empty();
    }, std::chrono::seconds(4));
    expect(recovered, "native session reconnects and resumes decoding after the server returns");
    expect(registry.stop(handle, error), "native reconnect session stops cleanly");
    expect(registry.destroy(handle), "native reconnect session is destroyed cleanly");
    server.join();
}

void testNativeReceiverStopDuringConnect() {
    using openadsb::android_runtime::ReceiverSessionRegistry;
    FakeRtlTcpServer server;
    expect(server.ready(), "native connecting fake rtl_tcp server is available");
    if (!server.ready()) return;
    std::atomic<bool> accepted{false};
    server.start([&](TestSocket socket) {
        accepted.store(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        sendHeader(socket);
    });
    ReceiverSessionRegistry registry;
    const auto handle = registry.create("127.0.0.1", server.port());
    std::string error;
    expect(registry.configure(handle, DeviceConfig{1090000000U, 2000000U, std::nullopt, true}, error),
           "connecting session configures");
    expect(registry.start(handle, error), "connecting session starts asynchronously");
    const auto accept_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    while (!accepted.load() && std::chrono::steady_clock::now() < accept_deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    expect(accepted.load(), "fake server accepted the client during the connecting state");
    const auto stop_started = std::chrono::steady_clock::now();
    expect(registry.stop(handle, error), "stop during connection returns after bounded connect cleanup");
    const auto stop_elapsed = std::chrono::steady_clock::now() - stop_started;
    expect(stop_elapsed < std::chrono::seconds(2), "stop during connection does not block indefinitely");
    expect(registry.destroy(handle), "connecting session can be destroyed after stop");
    server.join();
}

void testNativeReceiverStopDuringReconnectBackoff() {
    using openadsb::android_runtime::ReceiverSessionPhase;
    using openadsb::android_runtime::ReceiverSessionRegistry;
    FakeRtlTcpServer server;
    expect(server.ready(), "native reconnect-stop fake rtl_tcp server is available");
    if (!server.ready()) return;
    server.start([](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        receiveExact(socket, commands.data(), commands.size());
        // Returning closes the peer while the native session is active.
    });
    ReceiverSessionRegistry registry;
    const auto handle = registry.create("127.0.0.1", server.port());
    std::string error;
    expect(registry.configure(handle, DeviceConfig{1090000000U, 2000000U, std::nullopt, true}, error),
           "reconnect-stop session configures");
    expect(registry.start(handle, error), "reconnect-stop session starts");
    server.join();
    const bool waiting_to_reconnect = waitForNativeSession(registry, handle, [](const auto& snapshot) {
        return snapshot.phase == ReceiverSessionPhase::Reconnecting;
    }, std::chrono::seconds(2));
    expect(waiting_to_reconnect, "session enters reconnect state after loopback peer disconnects");
    const auto stop_started = std::chrono::steady_clock::now();
    expect(registry.stop(handle, error), "stop cancels the reconnect wait");
    expect(std::chrono::steady_clock::now() - stop_started < std::chrono::seconds(1),
           "stop during reconnect backoff wakes promptly");
    const auto stopped = registry.snapshot(handle);
    expect(stopped && stopped->phase == ReceiverSessionPhase::Idle && !stopped->connected,
           "stop during reconnect leaves an idle disconnected session");
    expect(registry.destroy(handle), "reconnect-stop session releases its handle");
}

void testRtlTcpDeviceStopCancelsPendingRead() {
    FakeRtlTcpServer server;
    expect(server.ready(), "rtl_tcp device cancellation server is available");
    if (!server.ready()) return;
    server.start([](TestSocket socket) {
        sendHeader(socket);
        std::array<std::uint8_t, 20> commands{};
        if (!receiveExact(socket, commands.data(), commands.size())) return;
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    });

    RtlTcpDevice device("127.0.0.1", server.port());
    expect(device.open().ok(), "rtl_tcp device opens before cancellation test");
    expect(device.configure(DeviceConfig{1090000000U, 2000000U, std::nullopt, true}).ok(),
           "rtl_tcp device configures before cancellation test");
    expect(device.start().ok(), "rtl_tcp device starts before cancellation test");
    Result read_result;
    std::thread reader([&] {
        SampleBlock samples;
        read_result = device.readSamples(samples, 64U);
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto start_time = std::chrono::steady_clock::now();
    const auto stopped = device.stop();
    const auto stop_time = std::chrono::steady_clock::now() - start_time;
    reader.join();
    expect(stopped.ok() && stop_time < std::chrono::milliseconds(500),
           "stop cancels a pending read within a bounded interval");
    expect(read_result.error == ErrorCode::Cancelled,
           "a concurrent read reports cancellation after stop");
    device.close();
    server.join();
}

} // namespace

int main() {
    testStreamAndCoreForwarding();
    testInvalidAndEmptyStreams();
    testDisconnectReconnectAndStop();
    testRtlTcpDeviceLifecycleAndCoreForwarding();
    testRtlTcpDeviceReconnectsAfterDisconnect();
    testRtlTcpDeviceGainAgcContract();
    testRtlTcpDeviceStopCancelsPendingRead();
    testNativeReceiverSessionHandlesAndPipeline();
    testNativeReceiverSessionReconnectsAfterDisconnect();
    testNativeReceiverStopDuringConnect();
    testNativeReceiverStopDuringReconnectBackoff();
    if (failures != 0) {
        std::cerr << failures << " rtl_tcp test(s) failed\n";
        return 1;
    }
    std::cout << "All rtl_tcp protocol/client tests passed\n";
    return 0;
}
