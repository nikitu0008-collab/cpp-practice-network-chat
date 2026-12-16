#include "../include/TcpClient.hpp"

#include <print>

TcpClient::~TcpClient() {
    close();
}

[[nodiscard]]
auto TcpClient::connectTo(const std::string& ip, u16 port) -> bool {
    std::println("[TCP] TODO: implement connectTo() to {}:{} (skeleton)", ip, port);
    close();
    return false;
}

[[nodiscard]]
auto TcpClient::sendAll(const std::string& data) const -> bool {
    std::println("[TCP] TODO: implement sendAll() ({} bytes, skeleton)", data.size());
    return false;
}

[[nodiscard]]
auto TcpClient::recvSome(std::string& out) const -> i32 {
    out.clear();
    return -1;
}

[[nodiscard]]
auto TcpClient::recvLine(std::string& line) const -> bool {
    line.clear();
    return false;
}

auto TcpClient::close() -> void {
    closeSocket(socket_);
}

[[nodiscard]]
auto TcpClient::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}

[[nodiscard]]
auto TcpClient::sendLine(const std::string& ip, u16 port, const std::string& line) -> bool {
    std::println("[TCP] TODO: implement sendLine() to {}:{} ({} bytes, skeleton)", ip, port, line.size());
    return false;
}
