#pragma once

#include "Common.hpp"
#include "PeerManager.hpp"

#include <atomic>
#include <cstdint>
#include <string>

// TCP-сервер: слушает 49500/TCP, принимает входящие соединения,
// читает одну строку до '\n', выводит сообщение в консоль и отправляет ACK.
class TcpServer {
public:
    TcpServer() = default;
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    bool listen(uint16_t port, int backlog = 16);
    void acceptLoop(std::atomic<bool>& running, PeerManager& peers, const std::string& selfId,
                    const std::string& selfNick);
    void close();
    bool isOpen() const;

private:
    SocketHandle listenSocket_ = kInvalidSocket;

    static bool setSocketRecvTimeout(SocketHandle sock, int milliseconds);
    static bool sendAll(SocketHandle sock, const std::string& data);
    static bool recvLine(SocketHandle sock, std::string& line);
    static void handleClient(SocketHandle clientSock, const std::string& clientIp, PeerManager& peers,
                             const std::string& selfId, const std::string& selfNick);
};
