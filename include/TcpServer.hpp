#pragma once

#include "Common.hpp"
#include "PeerManager.hpp"

#include <atomic>
#include <string>

class TcpServer {
  public:
    TcpServer() = default;
    ~TcpServer();

    [[nodiscard]]
    auto listen(u16 port, i32 backlog = SOMAXCONN) -> bool;
    auto acceptLoop(std::atomic<bool> &running, PeerManager &peers, const std::string &selfId,
                    const std::string &selfNick) -> void;
    auto close() -> void;
    [[nodiscard]]
    auto isOpen() const -> bool;

  private:
    SocketHandle listenSocket_ = kInvalidSocket;

    [[nodiscard]]
    static auto setSocketRecvTimeout(SocketHandle sock, i32 milliseconds) -> bool;
    [[nodiscard]]
    static auto sendAll(SocketHandle sock, const std::string &data) -> bool;
    [[nodiscard]]
    static auto recvLine(SocketHandle sock, std::string &line) -> bool;
    static auto handleClient(SocketHandle clientSock, const std::string &clientIp,
                             PeerManager &peers, const std::string &selfId,
                             const std::string &selfNick) -> void;
};
