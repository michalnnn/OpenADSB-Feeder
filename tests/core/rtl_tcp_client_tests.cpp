#include "openadsb/sdr/RtlTcpClient.hpp"
#include "openadsb/receiver_pipeline.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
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
#include <unistd.h>
using TestSocket = int;
using SocketAddressLength = socklen_t;
constexpr TestSocket kInvalidTestSocket = -1;
void closeTestSocket(TestSocket socket) { if (socket != kInvalidTestSocket) ::close(socket); }
#endif

namespace {

int failures = 0;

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

} // namespace

int main() {
    testStreamAndCoreForwarding();
    testInvalidAndEmptyStreams();
    testDisconnectReconnectAndStop();
    if (failures != 0) {
        std::cerr << failures << " rtl_tcp test(s) failed\n";
        return 1;
    }
    std::cout << "All rtl_tcp protocol/client tests passed\n";
    return 0;
}
