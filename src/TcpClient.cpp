#include "TcpClient.hpp"

#include <cstdint>
#include <print>
#include <string>

using u16 = uint16_t;

TcpClient::~TcpClient() { close(); }

[[nodiscard]]
auto TcpClient::connectTo(const std::string &ip, u16 port) -> bool {
    (void)ip;
    (void)port;
    std::println("[TCP] TODO: implement connectTo() (skeleton)");
    close();
    return false;
}

[[nodiscard]]
auto TcpClient::sendAll(const std::string &data) const -> bool {
    (void)data;
    return false;
}

[[nodiscard]]
auto TcpClient::recvSome(std::string &out) const -> int {
    out.clear();
    return -1;
}

[[nodiscard]]
auto TcpClient::recvLine(std::string &line) const -> bool {
    line.clear();
    return false;
}

auto TcpClient::close() -> void { closeSocket(socket_); }

[[nodiscard]]
auto TcpClient::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}

[[nodiscard]]
auto TcpClient::sendLine(const std::string &ip, uint16_t port, const std::string &line) -> bool {
    (void)ip;
    (void)port;
    (void)line;
    return false;
}
