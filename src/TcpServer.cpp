#include "TcpServer.hpp"

#include <iostream>
#include <print>

TcpServer::TcpServer() = default;

TcpServer::~TcpServer() {
    close();
}

auto TcpServer::listen(uint16_t port, int backlog) -> bool {
    (void)port;
    (void)backlog;
    std::println("[TCP] TODO: implement listen() (skeleton).");
    return false;
}

auto TcpServer::acceptLoop(std::atomic<bool>& running,
                           std::vector<Peer>& peers,
                           std::mutex& peersMutex,
                           const std::string& selfId,
                           const std::string& selfNick) -> void {
    (void)running;
    (void)peers;
    (void)peersMutex;
    (void)selfId;
    (void)selfNick;
    std::println("[TCP] TODO: implement acceptLoop() (skeleton).");
}

auto TcpServer::close() -> void {
    closeSocket(listenSocket_);
}

auto TcpServer::isOpen() const -> bool {
    return listenSocket_ != kInvalidSocket;
}
