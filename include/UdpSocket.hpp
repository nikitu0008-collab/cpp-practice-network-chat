#pragma once

#include "Common.hpp"

#include <string>

class UdpSocket {
public:
    UdpSocket() = default;
    ~UdpSocket();

    [[nodiscard]]
    auto open() -> bool;
    [[nodiscard]]
    auto bindPort(u16 port) -> bool;
    [[nodiscard]]
    auto enableBroadcast(bool enabled = true) -> bool;
    [[nodiscard]]
    auto setRecvTimeoutMs(i32 milliseconds) -> bool;
    [[nodiscard]]
    auto sendTo(const std::string& ip, u16 port, const std::string& data) const -> bool;
    [[nodiscard]]
    auto recvFrom(std::string& outData, std::string& senderIp, u16& senderPort) const -> i32;
    auto close() -> void;
    [[nodiscard]]
    auto isOpen() const -> bool;

private:
    SocketHandle socket_ = kInvalidSocket;
};
