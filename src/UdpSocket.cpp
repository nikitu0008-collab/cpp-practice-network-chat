#include "../include/UdpSocket.hpp"
#include "../include/Common.hpp"

#include <cstdint>
#include <print>
#include <string>
#include <winsock2.h>

using u16 = uint16_t;

UdpSocket::~UdpSocket() { close(); }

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
    (void)port;
    std::println("[UDP] TODO: implement bindPort() (skeleton)");
    return false;
}

[[nodiscard]]
auto UdpSocket::enableBroadcast(bool enabled) -> bool {
    (void)enabled;
    return false;
}

[[nodiscard]]
auto UdpSocket::setRecvTimeoutMs(int milliseconds) -> bool {
    (void)milliseconds;
    return false;
}

[[nodiscard]]
auto UdpSocket::sendTo(const std::string &ip, u16 port, const std::string &data) const -> bool {
    (void)ip;
    (void)port;
    (void)data;
    return false;
}

[[nodiscard]]
auto UdpSocket::recvFrom(std::string &outData, std::string &senderIp, u16 &senderPort) const
    -> int {
    outData.clear();
    senderIp.clear();
    senderPort = 0;
    return -1;
}

auto UdpSocket::close() -> void { closeSocket(socket_); }

[[nodiscard]]
auto UdpSocket::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}
