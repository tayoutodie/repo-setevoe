#pragma once
#include "net.hpp"
#include <cstdint>
#include <string>
#include <utility>

class TcpSocket {
protected:
    net::socket_t socket_ = net::invalid_socket;

    TcpSocket() = default;
    explicit TcpSocket(net::socket_t socket) : socket_(socket) {}

    void send_line(const std::string& text) {
        if (socket_ == net::invalid_socket || !net::send_line(socket_, text)) {
            throw std::runtime_error("Ошибка отправки данных");
        }
    }

    bool receive_line(std::string& text) {
        if (socket_ == net::invalid_socket) return false;
        return net::receive_line(socket_, text);
    }

    void close() noexcept {
        if (socket_ != net::invalid_socket) {
            net::shutdown_both(socket_);
            net::close_socket(socket_);
            socket_ = net::invalid_socket;
        }
    }

public:
    ~TcpSocket() { close(); }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept : socket_(other.socket_) {
        other.socket_ = net::invalid_socket;
    }

    TcpSocket& operator=(TcpSocket&& other) noexcept {
        if (this != &other) {
            close();
            socket_ = other.socket_;
            other.socket_ = net::invalid_socket;
        }
        return *this;
    }
};

class TcpClient final : protected TcpSocket {
public:
    TcpClient() = default;

    // Публично открываем только нужные клиенту операции базового класса.
    using TcpSocket::send_line;
    using TcpSocket::receive_line;

    void connect(const std::string& host, std::uint16_t port) {
        close();
        socket_ = net::connect_to(host, port);
    }

private:
    explicit TcpClient(net::socket_t socket) : TcpSocket(socket) {}
    friend class TcpServer;
};

class TcpServer final : protected TcpSocket {
public:
    void listen(std::uint16_t port) {
        close();
        socket_ = net::listen_on(port);
    }

    TcpClient accept_client() {
        if (socket_ == net::invalid_socket) {
            throw std::runtime_error("Сначала вызовите listen()");
        }
        return TcpClient(net::accept_one(socket_));
    }
};
