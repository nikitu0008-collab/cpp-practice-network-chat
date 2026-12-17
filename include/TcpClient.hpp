#pragma once

#include "Common.hpp"

#include <string>

class TcpClient {
public:
    TcpClient() = default;
    ~TcpClient();

    [[nodiscard]]
    auto connectTo(const std::string& ip, u16 port) -> bool;
    [[nodiscard]]
    auto sendAll(const std::string& data) const -> bool;
    [[nodiscard]]
    auto recvSome(std::string& out) const -> i32;
    [[nodiscard]]
    auto recvLine(std::string& line) const -> bool;
    auto close() -> void;
    [[nodiscard]]
    auto isOpen() const -> bool;

    [[nodiscard]]
    static auto sendLine(const std::string& ip, u16 port, const std::string& line) -> bool;

private:
    SocketHandle socket_ = kInvalidSocket;
};
