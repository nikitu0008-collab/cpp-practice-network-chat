#include "../include/TcpServer.hpp"

#include <chrono>
#include <print>
#include <thread>
#include <vector>

TcpServer::~TcpServer() { close(); }

auto TcpServer::listen(u16 port, i32 backlog) -> bool {
    close();
    listen_socket_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket_ == k_invalid_socket) {
        std::println(stderr, "[TCP] socket() failed");
        return false;
    }

    int reuse = 1;
#ifdef _WIN32
    setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse),
               sizeof(reuse));
#else
    setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    sockaddr_in server_info{};
    server_info.sin_family = AF_INET;
    server_info.sin_port = htons(port);
    server_info.sin_addr.s_addr = htonl(INADDR_ANY);

    if (::bind(listen_socket_, reinterpret_cast<sockaddr *>(&server_info),
               static_cast<int>(sizeof(server_info))) != 0) {
        std::println(stderr, "[TCP] bind() failed on port {}", port);
        close();
        return false;
    }

    if (::listen(listen_socket_, backlog) != 0) {
        std::println(stderr, "[TCP] listen() failed on port {}", port);
        close();
        return false;
    }

    const bool timeout_set = setSocketRecvTimeout(listen_socket_, 1000);
    if (!timeout_set) {
        std::println(stderr, "[TCP] failed to set listen timeout");
        close();
        return false;
    }

    std::println("[TCP] listening on port {}", port);
    return true;
}

auto TcpServer::acceptLoop(std::atomic<bool> &running, PeerManager &peers,
                           const std::string &self_id, const std::string &self_nick) -> void {
    std::vector<std::thread> workers;

    while (running.load()) {
        if (!isOpen()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        sockaddr_in client_info{};
#ifdef _WIN32
        int client_info_size = static_cast<int>(sizeof(client_info));
#else
        socklen_t client_info_size = static_cast<socklen_t>(sizeof(client_info));
#endif
        SocketHandle client_sock =
            ::accept(listen_socket_, reinterpret_cast<sockaddr *>(&client_info), &client_info_size);
        if (client_sock == k_invalid_socket) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        const bool client_timeout_set = setSocketRecvTimeout(client_sock, 2000);
        if (!client_timeout_set) {
            std::println(stderr, "[TCP] failed to set client timeout");
        }

        std::string client_ip(INET_ADDRSTRLEN, '\0');
        const bool ip_converted =
            inet_ntop(AF_INET, &client_info.sin_addr, client_ip.data(), INET_ADDRSTRLEN) != nullptr;
        if (!ip_converted) {
            client_ip = "unknown";
        } else {
            const std::size_t end = client_ip.find('\0');
            if (end != std::string::npos) {
                client_ip.resize(end);
            }
        }

        workers.emplace_back(
            [client_sock, client_ip, &peers, &self_id, &self_nick]() mutable -> void {
                handleClient(client_sock, client_ip, peers, self_id, self_nick);
                closeSocket(client_sock);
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
    if (sock == k_invalid_socket) {
        return false;
    }

    std::size_t total_sent = 0;
    while (total_sent < data.size()) {
        const int sent_bytes =
            ::send(sock, data.data() + total_sent, static_cast<int>(data.size() - total_sent), 0);
        if (sent_bytes <= 0) {
            return false;
        }
        total_sent += static_cast<std::size_t>(sent_bytes);
    }
    return true;
}

auto TcpServer::recvLine(SocketHandle sock, std::string &line) -> bool {
    line.clear();
    if (sock == k_invalid_socket) {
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

auto TcpServer::handleClient(SocketHandle client_sock, const std::string &client_ip,
                             PeerManager &peers, const std::string &self_id,
                             const std::string &self_nick) -> void {
    std::string line;
    if (!recvLine(client_sock, line)) {
        return;
    }

    ChatMessage msg;
    if (!parseMessage(line, msg)) {
        std::println("[TCP] invalid message from {}", client_ip);
        return;
    }

    if (msg.type == "MSG") {
        Peer peer;
        peer.id = msg.sender_id;
        peer.nick = msg.nick;
        peer.ip = client_ip;
        peers.addOrUpdate(peer);

        std::println("[MSG] {} ({}): {}", msg.nick, msg.sender_id, msg.payload);
        const std::string ack = makeMessage("ACK", self_id, self_nick, "");
        const bool ok = sendAll(client_sock, ack);
        if (!ok) {
            std::println(stderr, "[TCP] failed to send ACK to {}", client_ip);
        }
        return;
    }

    std::println("[TCP] unsupported message type '{}' from {}", msg.type, client_ip);
}

auto TcpServer::close() -> void { closeSocket(listen_socket_); }

auto TcpServer::isOpen() const -> bool { return listen_socket_ != k_invalid_socket; }
