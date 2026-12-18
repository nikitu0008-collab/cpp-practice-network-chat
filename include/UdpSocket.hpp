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
    auto sendTo(const std::string &ip, u16 port, const std::string &data) const -> bool;
    [[nodiscard]]
    auto recvFrom(std::string &out_data, std::string &sender_ip, u16 &sender_port) -> i32;
    auto close() -> void;
    [[nodiscard]]
    auto isOpen() const -> bool;

  private:
    SocketHandle socket_ = k_invalid_socket;
};
