#include "UdpSocket.hpp"

#include <print>

UdpSocket::UdpSocket() = default;

UdpSocket::~UdpSocket() {
    close();
}

auto UdpSocket::open() -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == kInvalidSocket) {
        std::println(stderr, "[UDP] socket() failed");
        return false;
    }
    return true;
}

auto UdpSocket::bindPort(uint16_t port) -> bool {
    (void)port;
    std::println("[UDP] TODO: implement bindPort() (skeleton).");
    return false;
}

auto UdpSocket::enableBroadcast(bool enabled) -> bool {
    (void)enabled;
    return false;
}

auto UdpSocket::setRecvTimeoutMs(int milliseconds) -> bool {
    (void)milliseconds;
    return false;
}

auto UdpSocket::sendTo(const std::string& ip, uint16_t port, const std::string& data) const -> bool {
    (void)ip;
    (void)port;
    (void)data;
    return false;
}

int UdpSocket::recvFrom(std::string& outData, std::string& senderIp, uint16_t& senderPort) const {
    outData.clear();
    senderIp.clear();
    senderPort = 0;
    return -1;
}

auto UdpSocket::close() -> void {
    closeSocket(socket_);
}

auto UdpSocket::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}
