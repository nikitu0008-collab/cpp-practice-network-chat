#include "TcpServer.hpp"

#include <chrono>
#include <cstdint>
#include <print>
#include <thread>

using u16 = uint16_t;

TcpServer::~TcpServer() { close(); }

[[nodiscard]]
auto TcpServer::listen(u16 port, int backlog) -> bool {
    (void)port;
    (void)backlog;
    std::println("[TCP] TODO: implement listen() (skeleton)");
    return false;
}

auto TcpServer::acceptLoop(std::atomic<bool> &running, PeerManager &peers,
                           const std::string &selfId, const std::string &selfNick) -> void {
    (void)peers;
    (void)selfId;
    (void)selfNick;
    while (running.load()) {
        // TODO: accept(), recvLine(), parseMessage(), вывод, ACK, close.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

auto TcpServer::close() -> void { closeSocket(listenSocket_); }

[[nodiscard]]
auto TcpServer::isOpen() const -> bool {
    return listenSocket_ != kInvalidSocket;
}
