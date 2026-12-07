#pragma once

#include <cerrno>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace net {

#ifdef _WIN32
using socket_t = SOCKET;
inline constexpr socket_t invalid_socket = INVALID_SOCKET;
inline constexpr int send_direction = SD_SEND;
inline constexpr int both_directions = SD_BOTH;
#else
using socket_t = int;
inline constexpr socket_t invalid_socket = -1;
inline constexpr int send_direction = SHUT_WR;
inline constexpr int both_directions = SHUT_RDWR;
#endif

class Runtime {
public:
    Runtime() {
#ifdef _WIN32
        WSADATA data{};
        if (::WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            throw std::runtime_error("WSAStartup failed");
        }
#endif
    }

    ~Runtime() {
#ifdef _WIN32
        ::WSACleanup();
#endif
    }

    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;
};

inline void close_socket(socket_t socket) {
    if (socket == invalid_socket) return;
#ifdef _WIN32
    ::closesocket(socket);
#else
    ::close(socket);
#endif
}

inline void shutdown_send(socket_t socket) { ::shutdown(socket, send_direction); }
inline void shutdown_both(socket_t socket) { ::shutdown(socket, both_directions); }

inline bool interrupted() {
#ifdef _WIN32
    return ::WSAGetLastError() == WSAEINTR;
#else
    return errno == EINTR;
#endif
}

inline socket_t tcp_socket() {
    const auto socket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socket == invalid_socket) throw std::runtime_error("socket failed");
    return socket;
}

inline socket_t connect_to(const std::string& host, std::uint16_t port) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (::inet_pton(AF_INET, host.c_str(), &address.sin_addr) != 1) {
        throw std::invalid_argument("expected an IPv4 address");
    }
    const auto socket = tcp_socket();
    if (::connect(socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        close_socket(socket);
        throw std::runtime_error("connect failed");
    }
    return socket;
}

inline socket_t listen_on(std::uint16_t port, int backlog = SOMAXCONN) {
    const auto socket = tcp_socket();
#ifndef _WIN32
    const int reuse = 1;
    ::setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    if (::bind(socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0 ||
        ::listen(socket, backlog) != 0) {
        close_socket(socket);
        throw std::runtime_error("bind or listen failed");
    }
    return socket;
}

inline socket_t accept_one(socket_t listener) {
    socket_t peer;
    do {
        peer = ::accept(listener, nullptr, nullptr);
    } while (peer == invalid_socket && interrupted());
    if (peer == invalid_socket) throw std::runtime_error("accept failed");
    return peer;
}

inline constexpr std::size_t max_line_size = 64 * 1024;

inline bool send_line(socket_t socket, std::string_view text) {
    if (text.size() > max_line_size || text.find('\n') != std::string_view::npos) return false;
    std::string packet(text);
    packet += '\n';
#if defined(MSG_NOSIGNAL)
    constexpr int flags = MSG_NOSIGNAL;
#else
    constexpr int flags = 0;
#endif
    std::size_t sent = 0;
    while (sent < packet.size()) {
        const auto count = ::send(socket, packet.data() + sent,
                                  static_cast<int>(packet.size() - sent), flags);
        if (count < 0 && interrupted()) continue;
        if (count <= 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

inline bool receive_line(socket_t socket, std::string& text) {
    text.clear();
    for (;;) {
        char ch;
        const auto count = ::recv(socket, &ch, 1, 0);
        if (count < 0 && interrupted()) continue;
        if (count <= 0) return false;
        if (ch == '\n') {
            if (!text.empty() && text.back() == '\r') text.pop_back();
            return true;
        }
        if (text.size() == max_line_size) return false;
        text += ch;
    }
}

} // namespace net
