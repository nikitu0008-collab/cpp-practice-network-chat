#include "../include/TcpClient.hpp"

TcpClient::~TcpClient() { close(); }

[[nodiscard]]
auto TcpClient::connectTo(const std::string &ip, u16 port) -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socket_ == k_invalid_socket) {
        logError("[TCP] socket() failed");
        return false;
    }

    const DWORD timeout = 3000;
    setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
               sizeof(timeout));

    sockaddr_in server_info{};
    server_info.sin_family = AF_INET;
    server_info.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &server_info.sin_addr) != 1) {
        logError("[TCP] invalid address: " + ip);
        close();
        return false;
    }

    if (::connect(socket_, reinterpret_cast<sockaddr *>(&server_info),
                  static_cast<int>(sizeof(server_info))) != 0) {
        logError("[TCP] connect() failed: " + ip + ":" + std::to_string(port));
        close();
        return false;
    }

    return true;
}

[[nodiscard]]
auto TcpClient::sendAll(const std::string &data) const -> bool {
    if (socket_ == k_invalid_socket) {
        return false;
    }

    std::size_t total_sent = 0;
    while (total_sent < data.size()) {
        const int sent_bytes = ::send(socket_, data.data() + total_sent,
                                      static_cast<int>(data.size() - total_sent), 0);
        if (sent_bytes <= 0) {
            return false;
        }
        total_sent += static_cast<std::size_t>(sent_bytes);
    }

    return true;
}

[[nodiscard]]
auto TcpClient::recvSome(std::string &out) -> i32 {
    out.clear();
    if (socket_ == k_invalid_socket) {
        return -1;
    }

    std::string buffer(1024, '\n');
    const int received = ::recv(socket_, buffer.data(), static_cast<int>(buffer.size()), 0);
    if (received > 0) {
        out.assign(buffer.data(), static_cast<std::size_t>(received));
    }
    return received;
}

[[nodiscard]]
auto TcpClient::recvLine(std::string &line) -> bool {
    line.clear();
    if (socket_ == k_invalid_socket) {
        return false;
    }

    std::string ch(1, '\0');
    while (true) {
        const int received = ::recv(socket_, ch.data(), 1, 0);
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

auto TcpClient::close() -> void { closeSocket(socket_); }

[[nodiscard]]
auto TcpClient::isOpen() const -> bool {
    return socket_ != k_invalid_socket;
}

[[nodiscard]]
auto TcpClient::sendLine(const std::string &ip, u16 port, const std::string &line) -> bool {
    TcpClient client;
    if (!client.connectTo(ip, port)) {
        return false;
    }

    const bool ok = client.sendAll(line);
    client.close();
    return ok;
}
