#pragma once

#include "Common.hpp"

#include <cstdint>
#include <string>

class UdpSocket {
public:
    UdpSocket() = default;
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;

    bool open();
    bool bindPort(uint16_t port);
    bool enableBroadcast(bool enabled = true);
    bool setRecvTimeoutMs(int milliseconds);
    bool sendTo(const std::string& ip, uint16_t port, const std::string& data) const;
    int recvFrom(std::string& outData, std::string& senderIp, uint16_t& senderPort) const;
    void close();
    bool isOpen() const;

private:
    SocketHandle socket_ = kInvalidSocket;
};
