#include "../include/TcpServer.hpp"

#include <chrono>
#include <print>
#include <thread>

TcpServer::~TcpServer() {
    close();
}

[[nodiscard]]
bool TcpServer::listen(u16 port, i32 backlog) {
    (void)port;
    (void)backlog;
    std::println("[TCP] TODO: implement listen() (skeleton)");
    return false;
}

void TcpServer::acceptLoop(std::atomic<bool>& running, PeerManager& peers, const std::string& selfId,
                           const std::string& selfNick) {
    (void)peers;
    (void)selfId;
    (void)selfNick;
    while (running.load()) {
        // TODO: accept(), recvLine(), parseMessage(), вывод, ACK, close.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void TcpServer::close() {
    closeSocket(listenSocket_);
}

[[nodiscard]]
bool TcpServer::isOpen() const {
    return listenSocket_ != kInvalidSocket;
}
