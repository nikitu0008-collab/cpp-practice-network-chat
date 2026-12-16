#include "../include/UdpSocket.hpp"

#include <print>

UdpSocket::~UdpSocket() {
    close();
}

[[nodiscard]]
auto UdpSocket::open() -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == kInvalidSocket) {
        std::println(stderr, "[UDP] socket() failed");
        return false;
    }
    return true;
}

[[nodiscard]]
auto UdpSocket::bindPort(u16 port) -> bool {
    std::println("[UDP] bindPort() not implemented: port={}", port);
    return false;
}

[[nodiscard]]
auto UdpSocket::enableBroadcast(bool enabled) -> bool {
    std::println("[UDP] enableBroadcast() not implemented: enabled={}", enabled);
    return false;
}

[[nodiscard]]
auto UdpSocket::setRecvTimeoutMs(i32 milliseconds) -> bool {
    std::println("[UDP] setRecvTimeoutMs() not implemented: ms={}", milliseconds);
    return false;
}

[[nodiscard]]
auto UdpSocket::sendTo(const std::string& ip, u16 port, const std::string& data) const -> bool {
    std::println("[UDP] sendTo() not implemented: {}:{}, bytes={}", ip, port, data.size());
    return false;
}

[[nodiscard]]
auto UdpSocket::recvFrom(std::string& outData, std::string& senderIp, u16& senderPort) const -> i32 {
    outData.clear();
    senderIp.clear();
    senderPort = 0;
    return -1;
}

auto UdpSocket::close() -> void {
    closeSocket(socket_);
}

[[nodiscard]]
auto UdpSocket::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}
