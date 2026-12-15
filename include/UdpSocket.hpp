#pragma once

#include "Common.hpp"

#include <string>

class UdpSocket {
public:
    UdpSocket() = default;
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;

    bool open();
    bool bindPort(u16 port);
    bool enableBroadcast(bool enabled = true);
    bool setRecvTimeoutMs(i32 milliseconds);
    bool sendTo(const std::string& ip, u16 port, const std::string& data) const;
    i32 recvFrom(std::string& outData, std::string& senderIp, u16& senderPort) const;
    void close();
    bool isOpen() const;

private:
    SocketHandle socket_ = kInvalidSocket;
};
