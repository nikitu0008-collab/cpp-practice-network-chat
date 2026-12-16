#include "../include/TcpClient.hpp"

#include <cstring>
#include <print>

TcpClient::~TcpClient() {
    close();
}

[[nodiscard]]
auto TcpClient::connectTo(const std::string& ip, u16 port) -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socket_ == kInvalidSocket) {
        std::println(stderr, "[TCP] socket() failed");
        return false;
    }

    sockaddr_in serverInfo;
#ifdef _WIN32
    SecureZeroMemory(&serverInfo, sizeof(serverInfo));
#else
    std::memset(&serverInfo, 0, sizeof(serverInfo));
#endif
    serverInfo.sin_family = AF_INET;
    serverInfo.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &serverInfo.sin_addr) != 1) {
        std::println(stderr, "[TCP] invalid address: {}", ip);
        close();
        return false;
    }

    if (::connect(socket_, reinterpret_cast<sockaddr*>(&serverInfo), static_cast<int>(sizeof(serverInfo))) != 0) {
        std::println(stderr, "[TCP] connect() failed: {}:{}", ip, port);
        close();
        return false;
    }

    return true;
}

[[nodiscard]]
auto TcpClient::sendAll(const std::string& data) const -> bool {
    if (socket_ == kInvalidSocket) {
        return false;
    }

    std::size_t totalSent = 0;
    while (totalSent < data.size()) {
        const int sentBytes = ::send(socket_, data.data() + totalSent,
                                     static_cast<int>(data.size() - totalSent), 0);
        if (sentBytes <= 0) {
            return false;
        }
        totalSent += static_cast<std::size_t>(sentBytes);
    }

    return true;
}

[[nodiscard]]
auto TcpClient::recvSome(std::string& out) const -> i32 {
    out.clear();
    if (socket_ == kInvalidSocket) {
        return -1;
    }

    std::string buffer(1024, '\0');
    const int received = ::recv(socket_, buffer.data(), static_cast<int>(buffer.size()), 0);
    if (received > 0) {
        out.assign(buffer.data(), static_cast<std::size_t>(received));
    }
    return received;
}

[[nodiscard]]
auto TcpClient::recvLine(std::string& line) const -> bool {
    line.clear();
    if (socket_ == kInvalidSocket) {
        return false;
    }

    std::string ch(1, '\0');
    while (true) {
        const int received = ::recv(socket_, ch.data(), 1, 0);
        if (received <= 0) {
            return false;
        }
        line.push_back(ch[0]);
        if (ch[0] == '\n') {
            return true;
        }
        if (line.size() > 4096) {
            return false;
        }
    }
}

auto TcpClient::close() -> void {
    closeSocket(socket_);
}

[[nodiscard]]
auto TcpClient::isOpen() const -> bool {
    return socket_ != kInvalidSocket;
}

[[nodiscard]]
auto TcpClient::sendLine(const std::string& ip, u16 port, const std::string& line) -> bool {
    TcpClient client;
    if (!client.connectTo(ip, port)) {
        return false;
    }

    const bool ok = client.sendAll(line);
    client.close();
    return ok;
}
