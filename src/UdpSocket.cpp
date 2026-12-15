#include "../include/UdpSocket.hpp"

#include <print>

UdpSocket::~UdpSocket() {
    close();
}

[[nodiscard]]
bool UdpSocket::open() {
    close();
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == kInvalidSocket) {
        std::println(stderr, "[UDP] socket() failed");
        return false;
    }
    return true;
}

[[nodiscard]]
bool UdpSocket::bindPort(u16 port) {
    (void)port;
    std::println("[UDP] TODO: implement bindPort() (skeleton)");
    return false;
}

[[nodiscard]]
bool UdpSocket::enableBroadcast(bool enabled) {
    (void)enabled;
    return false;
}

[[nodiscard]]
bool UdpSocket::setRecvTimeoutMs(i32 milliseconds) {
    (void)milliseconds;
    return false;
}

[[nodiscard]]
bool UdpSocket::sendTo(const std::string& ip, u16 port, const std::string& data) const {
    (void)ip;
    (void)port;
    (void)data;
    return false;
}

[[nodiscard]]
i32 UdpSocket::recvFrom(std::string& outData, std::string& senderIp, u16& senderPort) const {
    outData.clear();
    senderIp.clear();
    senderPort = 0;
    return -1;
}

void UdpSocket::close() {
    closeSocket(socket_);
}

[[nodiscard]]
bool UdpSocket::isOpen() const {
    return socket_ != kInvalidSocket;
}
