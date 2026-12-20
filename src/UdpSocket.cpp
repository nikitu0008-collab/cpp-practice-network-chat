#include "../include/UdpSocket.hpp"

UdpSocket::~UdpSocket() { close(); }

[[nodiscard]]
auto UdpSocket::open() -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == k_invalid_socket) {
        logError("[UDP] socket() failed");
        return false;
    }
    return true;
}

[[nodiscard]]
auto UdpSocket::bindPort(u16 port) -> bool {
    if (!isOpen()) {
        logError("[UDP] bindPort(): socket is not open");
        return false;
    }

    int reuse = 1;
    setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse),
               sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(socket_, reinterpret_cast<sockaddr *>(&address),
               static_cast<int>(sizeof(address))) != 0) {
        logError("[UDP] bind() failed on port " + std::to_string(port));
        return false;
    }
    return true;
}

[[nodiscard]]
auto UdpSocket::enableBroadcast(bool enabled) -> bool {
    if (!isOpen()) {
        return false;
    }

    const int value = enabled ? 1 : 0;
    return setsockopt(socket_, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char *>(&value),
                      sizeof(value)) == 0;
}

[[nodiscard]]
auto UdpSocket::setRecvTimeoutMs(i32 milliseconds) -> bool {
    if (!isOpen()) {
        return false;
    }

    const DWORD timeout = static_cast<DWORD>(milliseconds);
    return setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
                      sizeof(timeout)) == 0;
}

[[nodiscard]]
auto UdpSocket::sendTo(const std::string &ip, u16 port, const std::string &data) const -> bool {
    if (socket_ == k_invalid_socket) {
        return false;
    }

    sockaddr_in target{};
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &target.sin_addr) != 1) {
        logError("[UDP] invalid address: " + ip);
        return false;
    }

    const int sent =
        ::sendto(socket_, data.data(), static_cast<int>(data.size()), 0,
                 reinterpret_cast<const sockaddr *>(&target), static_cast<int>(sizeof(target)));
    return sent == static_cast<int>(data.size());
}

[[nodiscard]]
auto UdpSocket::recvFrom(std::string &out_data, std::string &sender_ip, u16 &sender_port) -> i32 {
    out_data.clear();
    sender_ip.clear();
    sender_port = 0;
    if (socket_ == k_invalid_socket) {
        return -1;
    }

    std::string buffer(1024, '\n');
    sockaddr_in sender{};
    int sender_size = static_cast<int>(sizeof(sender));
    const int received = ::recvfrom(socket_, buffer.data(), static_cast<int>(buffer.size()), 0,
                                    reinterpret_cast<sockaddr *>(&sender), &sender_size);
    if (received <= 0) {
        return received;
    }

    buffer.resize(static_cast<std::size_t>(received));
    out_data = buffer;
    sender_port = ntohs(sender.sin_port);
    std::string ip_buffer(INET_ADDRSTRLEN, '\0');
    if (inet_ntop(AF_INET, &sender.sin_addr, ip_buffer.data(), ip_buffer.size()) != nullptr) {
        sender_ip = ip_buffer.c_str();
    }
    return received;
}

auto UdpSocket::close() -> void { closeSocket(socket_); }

[[nodiscard]]
auto UdpSocket::isOpen() const -> bool {
    return socket_ != k_invalid_socket;
}
