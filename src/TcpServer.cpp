#include "../include/TcpServer.hpp"

#include <chrono>
#include <print>
#include <thread>

TcpServer::~TcpServer() {
    close();
}

[[nodiscard]]
auto TcpServer::listen(u16 port, i32 backlog) -> bool {
    std::println("[TCP] TODO: implement listen() on port {} (backlog {}, skeleton)", port, backlog);
    return false;
}

auto TcpServer::acceptLoop(std::atomic<bool>& running, PeerManager& peers, const std::string& selfId,
                           const std::string& selfNick) -> void {
    std::println("[TCP] acceptLoop() stub: selfId={}, selfNick={}, known peers={}", selfId, selfNick, peers.size());
    while (running.load()) {
        // TODO: accept(), recvLine(), parseMessage(), вывод, ACK, close.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

auto TcpServer::close() -> void {
    closeSocket(listenSocket_);
}

[[nodiscard]]
auto TcpServer::isOpen() const -> bool {
    return listenSocket_ != kInvalidSocket;
}
