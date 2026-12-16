#pragma once

#include "Common.hpp"
#include "PeerManager.hpp"

#include <atomic>
#include <string>

// TCP-сервер: слушает 49500/TCP, принимает входящие соединения,
// читает строку до '\n', выводит сообщение и отвечает ACK.
class TcpServer {
public:
    TcpServer() = default;
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    auto operator=(const TcpServer&) -> TcpServer& = delete;

    auto listen(u16 port, i32 backlog = 16) -> bool;
    auto acceptLoop(std::atomic<bool>& running, PeerManager& peers, const std::string& selfId,
                    const std::string& selfNick) -> void;
    auto close() -> void;
    auto isOpen() const -> bool;

private:
    SocketHandle listenSocket_ = kInvalidSocket;

    static auto setSocketRecvTimeout(SocketHandle sock, i32 milliseconds) -> bool;
    static auto sendAll(SocketHandle sock, const std::string& data) -> bool;
    static auto recvLine(SocketHandle sock, std::string& line) -> bool;
    static auto handleClient(SocketHandle clientSock, const std::string& clientIp, PeerManager& peers,
                             const std::string& selfId, const std::string& selfNick) -> void;
};
