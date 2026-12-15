#include "UdpSocket.hpp"

#include <iostream>

UdpSocket::~UdpSocket() {
    close();
}

auto UdpSocket::open() -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == kInvalidSocket) {
        std::cerr << "[UDP] socket() failed\n";
        return false;
    }
    return true;
}

auto UdpSocket::bindPort(uint16_t port) -> bool {
    (void)port;
    std::cout << "[UDP] TODO: implement bindPort() (skeleton)\n";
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
