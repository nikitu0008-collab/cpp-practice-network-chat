#pragma once

#include "Common.hpp"

#include <string>

class TcpClient {
public:
    TcpClient() = default;
    ~TcpClient();

    TcpClient(const TcpClient&) = delete;
    auto operator=(const TcpClient&) -> TcpClient& = delete;

    auto connectTo(const std::string& ip, u16 port) -> bool;
    auto sendAll(const std::string& data) const -> bool;
    auto recvSome(std::string& out) const -> i32;
    auto recvLine(std::string& line) const -> bool;
    auto close() -> void;
    auto isOpen() const -> bool;

    // Convenience: one-shot connect + send + close.
    static auto sendLine(const std::string& ip, u16 port, const std::string& line) -> bool;

private:
    SocketHandle socket_ = kInvalidSocket;
};
