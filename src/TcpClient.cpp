#include "TcpClient.hpp"

#include <print>

TcpClient::TcpClient() = default;

TcpClient::~TcpClient() {
    close();
}

auto TcpClient::connectTo(const std::string& ip, uint16_t port) -> bool {
    (void)ip;
    (void)port;
    std::println("[TCP] TODO: implement connectTo() (skeleton).");
    close();
    return false;
}

auto TcpClient::sendAll(const std::string& data) const -> bool {
    (void)data;
    return false;
}

auto TcpClient::recvSome(std::string& out) const -> int {
    out.clear();
    return -1;
}

auto TcpClient::recvLine(std::string& line) const -> bool {
    line.clear();
    return false;
}

auto TcpClient::close() -> void {
    closeSocket(socket_);
}

auto TcpClient::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}

auto TcpClient::sendLine(const std::string& ip, uint16_t port, const std::string& line) -> bool {
    (void)ip;
    (void)port;
    (void)line;
    return false;
}
