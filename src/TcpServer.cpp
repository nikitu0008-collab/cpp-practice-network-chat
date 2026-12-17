#include "../include/TcpServer.hpp"

#include <chrono>
#include <print>
#include <thread>
#include <vector>

TcpServer::~TcpServer() { close(); }

auto TcpServer::listen(u16 port, i32 backlog) -> bool {
    close();
    listenSocket_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket_ == kInvalidSocket) {
        std::println(stderr, "[TCP] socket() failed");
        return false;
    }

    int reuse = 1;
#ifdef _WIN32
    setsockopt(listenSocket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse),
               sizeof(reuse));
#else
    setsockopt(listenSocket_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    sockaddr_in serverInfo{};
    serverInfo.sin_family = AF_INET;
    serverInfo.sin_port = htons(port);
    serverInfo.sin_addr.s_addr = htonl(INADDR_ANY);

    if (::bind(listenSocket_, reinterpret_cast<sockaddr *>(&serverInfo),
               static_cast<int>(sizeof(serverInfo))) != 0) {
        std::println(stderr, "[TCP] bind() failed on port {}", port);
        close();
        return false;
    }

    if (::listen(listenSocket_, backlog) != 0) {
        std::println(stderr, "[TCP] listen() failed on port {}", port);
        close();
        return false;
    }

    const bool timeoutSet = setSocketRecvTimeout(listenSocket_, 1000);
    if (!timeoutSet) {
        std::println(stderr, "[TCP] failed to set listen timeout");
        close();
        return false;
    }

    std::println("[TCP] listening on port {}", port);
    return true;
}

auto TcpServer::acceptLoop(std::atomic<bool> &running, PeerManager &peers,
                           const std::string &selfId, const std::string &selfNick) -> void {
    std::vector<std::thread> workers;

    while (running.load()) {
        if (!isOpen()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        sockaddr_in clientInfo{};
#ifdef _WIN32
        int clientInfoSize = static_cast<int>(sizeof(clientInfo));
#else
        socklen_t clientInfoSize = static_cast<socklen_t>(sizeof(clientInfo));
#endif
        SocketHandle clientSock =
            ::accept(listenSocket_, reinterpret_cast<sockaddr *>(&clientInfo), &clientInfoSize);
        if (clientSock == kInvalidSocket) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        const bool clientTimeoutSet = setSocketRecvTimeout(clientSock, 2000);
        if (!clientTimeoutSet) {
            std::println(stderr, "[TCP] failed to set client timeout");
        }

        std::string clientIp(INET_ADDRSTRLEN, '\0');
        const bool ipConverted =
            inet_ntop(AF_INET, &clientInfo.sin_addr, clientIp.data(), INET_ADDRSTRLEN) != nullptr;
        if (!ipConverted) {
            clientIp = "unknown";
        } else {
            const std::size_t end = clientIp.find('\0');
            if (end != std::string::npos) {
                clientIp.resize(end);
            }
        }

        workers.emplace_back([clientSock, clientIp, &peers, &selfId, &selfNick]() -> void {
            handleClient(clientSock, clientIp, peers, selfId, selfNick);
            closeSocket(clientSock);
        });
    }

    for (std::thread &worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

auto TcpServer::setSocketRecvTimeout(SocketHandle sock, i32 milliseconds) -> bool {
#ifdef _WIN32
    const DWORD timeout = static_cast<DWORD>(milliseconds);
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
                      sizeof(timeout)) == 0;
#else
    timeval timeout;
    timeout.tv_sec = milliseconds / 1000;
    timeout.tv_usec = (milliseconds % 1000) * 1000;
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
                      sizeof(timeout)) == 0;
#endif
}

auto TcpServer::sendAll(SocketHandle sock, const std::string &data) -> bool {
    if (sock == kInvalidSocket) {
        return false;
    }

    std::size_t totalSent = 0;
    while (totalSent < data.size()) {
        const int sentBytes =
            ::send(sock, data.data() + totalSent, static_cast<int>(data.size() - totalSent), 0);
        if (sentBytes <= 0) {
            return false;
        }
        totalSent += static_cast<std::size_t>(sentBytes);
    }
    return true;
}

auto TcpServer::recvLine(SocketHandle sock, std::string &line) -> bool {
    line.clear();
    if (sock == kInvalidSocket) {
        return false;
    }

    std::string ch(1, '\0');
    while (true) {
        const int received = ::recv(sock, ch.data(), 1, 0);
        if (received <= 0) {
            return false;
        }
        line.push_back(ch.at(0));
        if (ch.at(0) == '\n') {
            return true;
        }
        if (line.size() > 4096) {
            return false;
        }
    }
}

auto TcpServer::handleClient(SocketHandle clientSock, const std::string &clientIp,
                             PeerManager &peers, const std::string &selfId,
                             const std::string &selfNick) -> void {
    std::string line;
    if (!recvLine(clientSock, line)) {
        return;
    }

    ChatMessage msg;
    if (!parseMessage(line, msg)) {
        std::println("[TCP] invalid message from {}", clientIp);
        return;
    }

    if (msg.type == "MSG") {
        Peer peer;
        peer.id = msg.senderId;
        peer.nick = msg.nick;
        peer.ip = clientIp;
        peers.addOrUpdate(peer);

        std::println("[MSG] {} ({}): {}", msg.nick, msg.senderId, msg.payload);
        const std::string ack = makeMessage("ACK", selfId, selfNick, "");
        const bool ok = sendAll(clientSock, ack);
        if (!ok) {
            std::println(stderr, "[TCP] failed to send ACK to {}", clientIp);
        }
        return;
    }

    std::println("[TCP] unsupported message type '{}' from {}", msg.type, clientIp);
}

auto TcpServer::close() -> void { closeSocket(listenSocket_); }

auto TcpServer::isOpen() const -> bool { return listenSocket_ != kInvalidSocket; }
