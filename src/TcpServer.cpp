#include "TcpServer.hpp"

#include <chrono>
#include <iostream>
#include <thread>

TcpServer::~TcpServer() {
    close();
}

auto TcpServer::listen(uint16_t port, int backlog) -> bool {
    (void)port;
    (void)backlog;
    std::cout << "[TCP] TODO: implement listen() (skeleton)\n";
    return false;
}

auto TcpServer::acceptLoop(std::atomic<bool>& running, PeerManager& peers, const std::string& selfId,
                           const std::string& selfNick) -> void {
    (void)peers;
    (void)selfId;
    (void)selfNick;
    while (running.load()) {
        // TODO: accept(), recvLine(), parseMessage(), вывод, ACK, close.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

auto TcpServer::close() -> void {
    closeSocket(listenSocket_);
}

auto TcpServer::isOpen() const -> bool {
    return listenSocket_ != kInvalidSocket;
}
