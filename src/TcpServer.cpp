#include "../include/TcpServer.hpp"

#include <chrono>
#include <memory>
#include <thread>
#include <vector>

TcpServer::~TcpServer() { close(); }

auto TcpServer::listen(u16 port, i32 backlog) -> bool {
    close();
    listen_socket_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket_ == k_invalid_socket) {
        logError("[TCP] socket() failed");
        return false;
    }

    int reuse = 1;
    setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse),
               sizeof(reuse));

    sockaddr_in server_info{};
    server_info.sin_family = AF_INET;
    server_info.sin_port = htons(port);
    server_info.sin_addr.s_addr = htonl(INADDR_ANY);

    if (::bind(listen_socket_, reinterpret_cast<sockaddr *>(&server_info),
               static_cast<int>(sizeof(server_info))) != 0) {
        logError("[TCP] bind() failed on port " + std::to_string(port));
        close();
        return false;
    }

    if (::listen(listen_socket_, backlog) != 0) {
        logError("[TCP] listen() failed on port " + std::to_string(port));
        close();
        return false;
    }

    const bool timeout_set = setSocketRecvTimeout(listen_socket_, 1000);
    if (!timeout_set) {
        logError("[TCP] failed to set listen timeout");
        close();
        return false;
    }

    logLine("[TCP] listening on port " + std::to_string(port));
    return true;
}

auto TcpServer::acceptLoop(std::atomic<bool> &running, PeerManager &peers,
                           const std::string &self_id, const std::string &self_nick) -> void {
    struct Worker {
        std::thread thread;
        std::shared_ptr<std::atomic<bool>> finished;
    };
    std::vector<Worker> workers;

    while (running.load()) {
        for (auto it = workers.begin(); it != workers.end();) {
            if (it->finished->load()) {
                if (it->thread.joinable()) {
                    it->thread.join();
                }
                it = workers.erase(it);
            } else {
                it++;
            }
        }

        if (!isOpen()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        sockaddr_in client_info{};
        int client_info_size = static_cast<int>(sizeof(client_info));
        SocketHandle client_sock =
            ::accept(listen_socket_, reinterpret_cast<sockaddr *>(&client_info), &client_info_size);
        if (client_sock == k_invalid_socket) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        const bool client_timeout_set = setSocketRecvTimeout(client_sock, 2000);
        if (!client_timeout_set) {
            logError("[TCP] failed to set client timeout");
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

        const auto finished = std::make_shared<std::atomic<bool>>(false);
        std::thread worker(
            [client_sock, client_ip, &peers, &self_id, &self_nick, finished]() mutable {
                handleClient(client_sock, client_ip, peers, self_id, self_nick);
                closeSocket(client_sock);
                finished->store(true);
            });
        workers.push_back(Worker{std::move(worker), finished});
    }

    for (Worker &worker : workers) {
        if (worker.thread.joinable()) {
            worker.thread.join();
        }
    }
}

[[nodiscard]]
auto TcpServer::setSocketRecvTimeout(SocketHandle sock, i32 milliseconds) -> bool {
    const DWORD timeout = static_cast<DWORD>(milliseconds);
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
                      sizeof(timeout)) == 0;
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

[[nodiscard]]
auto TcpServer::recvLine(SocketHandle sock, std::string &line) -> bool {
    line.clear();
    if (sock == k_invalid_socket) {
        return false;
    }
    std::string ch(1, '\n');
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
        logLine("[TCP] invalid message from " + client_ip);
        return;
    }

    if (msg.type == "MSG") {
        Peer peer;
        peer.id = msg.sender_id;
        peer.nick = msg.nick;
        peer.ip = client_ip;
        peers.addOrUpdate(peer);

        logLine("[MSG] " + msg.nick + " (" + msg.sender_id + "): " + msg.payload);
        const std::string ack = makeMessage("ACK", self_id, self_nick, "") + "\n";
        const bool ok = sendAll(client_sock, ack);
        if (!ok) {
            logError("[TCP] failed to send ACK to " + client_ip);
        }
        return;
    }

    logLine("[TCP] unsupported message type '" + msg.type + "' from " + client_ip);
}

auto TcpServer::close() -> void { closeSocket(listen_socket_); }

[[nodiscard]]
auto TcpServer::isOpen() const -> bool {
    return listen_socket_ != k_invalid_socket;
}
