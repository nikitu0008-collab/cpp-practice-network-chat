#include "../include/TcpClient.hpp"

#include <print>

TcpClient::~TcpClient() {
    close();
}

[[nodiscard]]
bool TcpClient::connectTo(const std::string& ip, u16 port) {
    (void)ip;
    (void)port;
    std::println("[TCP] TODO: implement connectTo() (skeleton)");
    close();
    return false;
}

[[nodiscard]]
bool TcpClient::sendAll(const std::string& data) const {
    (void)data;
    return false;
}

[[nodiscard]]
i32 TcpClient::recvSome(std::string& out) const {
    out.clear();
    return -1;
}

[[nodiscard]]
bool TcpClient::recvLine(std::string& line) const {
    line.clear();
    return false;
}

void TcpClient::close() {
    closeSocket(socket_);
}

[[nodiscard]]
bool TcpClient::isOpen() const {
    return socket_ != kInvalidSocket;
}

[[nodiscard]]
bool TcpClient::sendLine(const std::string& ip, u16 port, const std::string& line) {
    (void)ip;
    (void)port;
    (void)line;
    return false;
}
