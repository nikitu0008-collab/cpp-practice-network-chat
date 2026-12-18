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
    auto acceptLoop(std::atomic<bool> &running, PeerManager &peers, const std::string &self_id,
                    const std::string &self_nick) -> void;
    auto close() -> void;
    [[nodiscard]]
    auto isOpen() const -> bool;

  private:
    SocketHandle listen_socket_ = k_invalid_socket;

    [[nodiscard]]
    static auto setSocketRecvTimeout(SocketHandle sock, i32 milliseconds) -> bool;
    [[nodiscard]]
    static auto sendAll(SocketHandle sock, const std::string &data) -> bool;
    [[nodiscard]]
    static auto recvLine(SocketHandle sock, std::string &line) -> bool;
    static auto handleClient(SocketHandle client_sock, const std::string &client_ip,
                             PeerManager &peers, const std::string &self_id,
                             const std::string &self_nick) -> void;
};
