#pragma once

#include "Common.hpp"

#include <string>

class TcpClient {
public:
    TcpClient() = default;
    ~TcpClient();

    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    bool connectTo(const std::string& ip, u16 port);
    bool sendAll(const std::string& data) const;
    i32 recvSome(std::string& out) const;
    bool recvLine(std::string& line) const;
    void close();
    bool isOpen() const;

    // Convenience: one-shot connect + send + close.
    static bool sendLine(const std::string& ip, u16 port, const std::string& line);

private:
    SocketHandle socket_ = kInvalidSocket;
};
