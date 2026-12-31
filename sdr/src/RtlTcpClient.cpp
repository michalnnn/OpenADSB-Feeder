#include "openadsb/sdr/RtlTcpClient.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace openadsb::sdr::rtltcp {
namespace {

#ifdef _WIN32
using NativeSocket = SOCKET;
constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;
int lastSocketError() noexcept { return WSAGetLastError(); }
void closeSocket(NativeSocket socket) noexcept {
    if (socket != kInvalidSocket) closesocket(socket);
}
#else
using NativeSocket = int;
constexpr NativeSocket kInvalidSocket = -1;
int lastSocketError() noexcept { return errno; }
void closeSocket(NativeSocket socket) noexcept {
    if (socket != kInvalidSocket) ::close(socket);
}
#endif

bool setNonBlocking(NativeSocket socket, bool enabled) noexcept {
#ifdef _WIN32
    u_long mode = enabled ? 1UL : 0UL;
    return ioctlsocket(socket, FIONBIO, &mode) == 0;
#else
    const int flags = fcntl(socket, F_GETFL, 0);
    if (flags < 0) return false;
    const int updated = enabled ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK);
    return fcntl(socket, F_SETFL, updated) == 0;
#endif
}

std::uint32_t readBigEndian32(const std::uint8_t* bytes) noexcept {
    return (static_cast<std::uint32_t>(bytes[0]) << 24U) |
           (static_cast<std::uint32_t>(bytes[1]) << 16U) |
           (static_cast<std::uint32_t>(bytes[2]) << 8U) |
           static_cast<std::uint32_t>(bytes[3]);
}

std::array<std::uint8_t, 5> makeCommand(std::uint8_t command,
                                        std::uint32_t parameter) noexcept {
    return {command,
            static_cast<std::uint8_t>((parameter >> 24U) & 0xFFU),
            static_cast<std::uint8_t>((parameter >> 16U) & 0xFFU),
            static_cast<std::uint8_t>((parameter >> 8U) & 0xFFU),
            static_cast<std::uint8_t>(parameter & 0xFFU)};
}

Result error(Status status, const char* message) {
    return {status, message};
}

} // namespace

struct Client::Impl {
    NativeSocket socket{kInvalidSocket};
    std::optional<DongleInfo> dongle_info;
    std::atomic<bool> stop_requested{false};
    bool peer_closed{false};
    bool has_pending_iq_byte{false};
    std::uint8_t pending_iq_byte{};
#ifdef _WIN32
    bool winsock_started{false};
#endif

    Impl() {
#ifdef _WIN32
        WSADATA data{};
        winsock_started = WSAStartup(MAKEWORD(2, 2), &data) == 0;
#endif
    }

    ~Impl() {
        close();
#ifdef _WIN32
        if (winsock_started) WSACleanup();
#endif
    }

    void close() noexcept {
        closeSocket(socket);
        socket = kInvalidSocket;
        dongle_info.reset();
        peer_closed = false;
        has_pending_iq_byte = false;
        pending_iq_byte = 0;
    }

    Result waitFor(bool writing, std::chrono::steady_clock::time_point deadline) {
        for (;;) {
            if (stop_requested.load(std::memory_order_relaxed)) {
                return error(Status::Cancelled, "rtl_tcp read was cancelled");
            }
            if (socket == kInvalidSocket) {
                return error(Status::NotConnected, "rtl_tcp socket is not connected");
            }
            const auto now = std::chrono::steady_clock::now();
            if (now >= deadline) return error(Status::Timeout, "rtl_tcp operation timed out");
            const auto remaining = std::chrono::duration_cast<std::chrono::microseconds>(deadline - now);
            const auto slice = std::min(
                remaining, std::chrono::duration_cast<std::chrono::microseconds>(
                               std::chrono::milliseconds(50)));
            timeval timeout{};
            timeout.tv_sec = static_cast<long>(slice.count() / 1000000);
            timeout.tv_usec = static_cast<long>(slice.count() % 1000000);
            fd_set read_set;
            fd_set write_set;
            FD_ZERO(&read_set);
            FD_ZERO(&write_set);
            if (writing) FD_SET(socket, &write_set);
            else FD_SET(socket, &read_set);
#ifdef _WIN32
            const int selected = select(0, writing ? nullptr : &read_set,
                                        writing ? &write_set : nullptr, nullptr, &timeout);
#else
            const int selected = select(socket + 1, writing ? nullptr : &read_set,
                                        writing ? &write_set : nullptr, nullptr, &timeout);
#endif
            if (selected > 0) return {};
            if (selected == 0) continue;
#ifdef _WIN32
            return error(Status::IoError, "rtl_tcp socket select failed");
#else
            if (errno == EINTR) continue;
            return error(Status::IoError, "rtl_tcp socket select failed");
#endif
        }
    }

    Result receiveExact(std::uint8_t* destination,
                        std::size_t count,
                        std::chrono::steady_clock::time_point deadline) {
        std::size_t received_total = 0;
        while (received_total < count) {
            const auto ready = waitFor(false, deadline);
            if (!ready.ok()) return ready;
#ifdef _WIN32
            const int received = recv(socket, reinterpret_cast<char*>(destination + received_total),
                                      static_cast<int>(count - received_total), 0);
#else
            const auto received = recv(socket, destination + received_total,
                                       count - received_total, 0);
#endif
            if (received == 0) return error(Status::Disconnected, "rtl_tcp closed during header read");
            if (received < 0) {
#ifdef _WIN32
                if (lastSocketError() == WSAEINTR) continue;
#else
                if (errno == EINTR) continue;
#endif
                return error(Status::IoError, "rtl_tcp header receive failed");
            }
            received_total += static_cast<std::size_t>(received);
        }
        return {};
    }

    Result sendAll(const std::uint8_t* source,
                   std::size_t count,
                   std::chrono::milliseconds timeout = std::chrono::seconds(2)) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        std::size_t sent_total = 0;
        while (sent_total < count) {
            const auto ready = waitFor(true, deadline);
            if (!ready.ok()) return ready;
#ifdef _WIN32
            const int sent = send(socket, reinterpret_cast<const char*>(source + sent_total),
                                  static_cast<int>(count - sent_total), 0);
#else
#ifdef MSG_NOSIGNAL
            constexpr int send_flags = MSG_NOSIGNAL;
#else
            constexpr int send_flags = 0;
#endif
            const auto sent = send(socket, source + sent_total, count - sent_total, send_flags);
#endif
            if (sent <= 0) return error(Status::IoError, "rtl_tcp command send failed");
            sent_total += static_cast<std::size_t>(sent);
        }
        return {};
    }

    Result sendCommand(std::uint8_t command, std::uint32_t parameter) {
        const auto bytes = makeCommand(command, parameter);
        return sendAll(bytes.data(), bytes.size());
    }
};

Client::Client() : impl_(std::make_unique<Impl>()) {}
Client::~Client() = default;

Result Client::connect(const std::string& host,
                       std::uint16_t port,
                       std::chrono::milliseconds header_timeout) {
    close();
    impl_->stop_requested.store(false, std::memory_order_relaxed);
#ifdef _WIN32
    if (!impl_->winsock_started) return error(Status::IoError, "Winsock initialization failed");
#endif
    if (host.empty() || port == 0 || header_timeout <= std::chrono::milliseconds::zero() ||
        header_timeout > kMaxOperationTimeout) {
        return error(Status::InvalidArgument, "host, port and a 1 ms..30 s header timeout are required");
    }
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    const auto service = std::to_string(port);
    addrinfo* addresses = nullptr;
    const int lookup = getaddrinfo(host.c_str(), service.c_str(), &hints, &addresses);
    if (lookup != 0 || addresses == nullptr) {
        if (addresses != nullptr) freeaddrinfo(addresses);
        return error(Status::IoError, "rtl_tcp host lookup failed");
    }

    const auto connect_deadline = std::chrono::steady_clock::now() + header_timeout;
    for (auto* address = addresses; address != nullptr; address = address->ai_next) {
        const auto candidate = ::socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (candidate == kInvalidSocket) continue;
#if !defined(_WIN32) && defined(SO_NOSIGPIPE)
        int no_sigpipe = 1;
        setsockopt(candidate, SOL_SOCKET, SO_NOSIGPIPE, &no_sigpipe, sizeof(no_sigpipe));
#endif
        bool established = false;
        if (setNonBlocking(candidate, true)) {
            const int connected = ::connect(candidate, address->ai_addr,
                                            static_cast<int>(address->ai_addrlen));
            if (connected == 0) {
                established = true;
            } else {
#ifdef _WIN32
                const int code = lastSocketError();
                const bool in_progress = code == WSAEWOULDBLOCK || code == WSAEINPROGRESS ||
                                         code == WSAEINVAL;
#else
                const bool in_progress = errno == EINPROGRESS;
#endif
                if (in_progress) {
                    impl_->socket = candidate;
                    const auto writable = impl_->waitFor(true, connect_deadline);
                    if (writable.ok()) {
                        int socket_error = 0;
#ifdef _WIN32
                        int error_length = sizeof(socket_error);
                        const int queried = getsockopt(candidate, SOL_SOCKET, SO_ERROR,
                                                       reinterpret_cast<char*>(&socket_error), &error_length);
#else
                        socklen_t error_length = sizeof(socket_error);
                        const int queried = getsockopt(candidate, SOL_SOCKET, SO_ERROR,
                                                       &socket_error, &error_length);
#endif
                        established = queried == 0 && socket_error == 0;
                    }
                    impl_->socket = kInvalidSocket;
                }
            }
        }
        if (established && setNonBlocking(candidate, false)) {
            impl_->socket = candidate;
            break;
        }
        closeSocket(candidate);
    }
    freeaddrinfo(addresses);
    if (impl_->socket == kInvalidSocket) {
        if (std::chrono::steady_clock::now() >= connect_deadline) {
            return error(Status::Timeout, "rtl_tcp connection timed out");
        }
        return error(Status::IoError, "rtl_tcp connection failed");
    }

    std::array<std::uint8_t, 12> header{};
    const auto received = impl_->receiveExact(header.data(), header.size(),
                                               connect_deadline);
    if (!received.ok()) {
        impl_->close();
        return received;
    }
    if (header[0] != 'R' || header[1] != 'T' || header[2] != 'L' || header[3] != '0') {
        impl_->close();
        return error(Status::ProtocolError, "rtl_tcp identification magic is not RTL0");
    }
    impl_->dongle_info = DongleInfo{readBigEndian32(header.data() + 4),
                                    readBigEndian32(header.data() + 8)};
    impl_->peer_closed = false;
    return {};
}

Result Client::configure(std::uint32_t center_frequency_hz,
                         std::uint32_t sample_rate_hz,
                         bool tuner_agc_enabled,
                         std::optional<std::int32_t> manual_gain_tenths_db,
                         bool rtl_agc_enabled) {
    if (!connected()) return error(Status::NotConnected, "rtl_tcp is not connected");
    if (center_frequency_hz == 0 || sample_rate_hz == 0 ||
        (tuner_agc_enabled == manual_gain_tenths_db.has_value())) {
        return error(Status::InvalidArgument, "invalid frequency, rate or AGC/manual-gain combination");
    }
    auto result = impl_->sendCommand(0x01, center_frequency_hz);
    if (!result.ok()) return result;
    result = impl_->sendCommand(0x02, sample_rate_hz);
    if (!result.ok()) return result;
    result = impl_->sendCommand(0x03, tuner_agc_enabled ? 0U : 1U);
    if (!result.ok()) return result;
    if (manual_gain_tenths_db) {
        result = impl_->sendCommand(0x04, static_cast<std::uint32_t>(*manual_gain_tenths_db));
        if (!result.ok()) return result;
    }
    return impl_->sendCommand(0x08, rtl_agc_enabled ? 1U : 0U);
}

Result Client::readIq(std::vector<std::uint8_t>& output,
                      std::size_t max_bytes,
                      std::chrono::milliseconds timeout) {
    output.clear();
    if (!connected()) return error(Status::NotConnected, "rtl_tcp is not connected");
    if (max_bytes < 2U || max_bytes > kMaxIqBytesPerRead || (max_bytes % 2U) != 0U ||
        timeout < std::chrono::milliseconds::zero() || timeout > kMaxOperationTimeout) {
        return error(Status::InvalidArgument, "IQ limit must be even, 2..64 KiB, timeout 0..30 s");
    }
    if (impl_->peer_closed) return error(Status::Disconnected, "rtl_tcp peer has closed the stream");
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (output.empty()) {
        if (impl_->stop_requested.load(std::memory_order_relaxed)) {
            return error(Status::Cancelled, "rtl_tcp read was cancelled");
        }
        const auto ready = impl_->waitFor(false, deadline);
        if (!ready.ok()) return ready;
        const auto remaining_output = max_bytes - output.size();
        const auto request = std::min<std::size_t>(remaining_output -
                                                       (impl_->has_pending_iq_byte ? 1U : 0U),
                                                   8192U);
        if (request == 0U) return error(Status::ProtocolError, "invalid internal IQ pair state");
        std::array<std::uint8_t, 8192> received_bytes{};
#ifdef _WIN32
        const int received = recv(impl_->socket, reinterpret_cast<char*>(received_bytes.data()),
                                  static_cast<int>(request), 0);
#else
        const auto received = recv(impl_->socket, received_bytes.data(), request, 0);
#endif
        if (received == 0) {
            impl_->peer_closed = true;
            impl_->has_pending_iq_byte = false;
            return error(Status::Disconnected, "rtl_tcp peer closed the IQ stream");
        }
        if (received < 0) {
#ifdef _WIN32
            if (lastSocketError() == WSAEINTR) continue;
#else
            if (errno == EINTR) continue;
#endif
            return error(Status::IoError, "rtl_tcp IQ receive failed");
        }
        for (int index = 0; index < received; ++index) {
            const auto value = received_bytes[static_cast<std::size_t>(index)];
            if (!impl_->has_pending_iq_byte) {
                impl_->pending_iq_byte = value;
                impl_->has_pending_iq_byte = true;
            } else {
                output.push_back(impl_->pending_iq_byte);
                output.push_back(value);
                impl_->has_pending_iq_byte = false;
                if (output.size() == max_bytes) break;
            }
        }
    }
    return {};
}

void Client::requestStop() noexcept {
    impl_->stop_requested.store(true, std::memory_order_relaxed);
}

void Client::close() noexcept {
    if (impl_) impl_->close();
}

bool Client::connected() const noexcept {
    return impl_ && impl_->socket != kInvalidSocket && impl_->dongle_info.has_value() &&
           !impl_->peer_closed;
}

std::optional<DongleInfo> Client::dongleInfo() const noexcept {
    return impl_ ? impl_->dongle_info : std::nullopt;
}

} // namespace openadsb::sdr::rtltcp
