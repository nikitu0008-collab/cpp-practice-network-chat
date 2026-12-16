#pragma once

#include "Common.hpp"

#include <string>

class UdpSocket {
public:
    UdpSocket() = default;
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    auto operator=(const UdpSocket&) -> UdpSocket& = delete;

    auto open() -> bool;
    auto bindPort(u16 port) -> bool;
    auto enableBroadcast(bool enabled = true) -> bool;
    auto setRecvTimeoutMs(i32 milliseconds) -> bool;
    auto sendTo(const std::string& ip, u16 port, const std::string& data) const -> bool;
    auto recvFrom(std::string& outData, std::string& senderIp, u16& senderPort) const -> i32;
    auto close() -> void;
    auto isOpen() const -> bool;

private:
    SocketHandle socket_ = kInvalidSocket;
};
