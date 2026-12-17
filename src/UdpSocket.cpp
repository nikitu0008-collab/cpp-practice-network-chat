#include "../include/UdpSocket.hpp"

#include <print>

UdpSocket::~UdpSocket() { close(); }

auto UdpSocket::open() -> bool {
    close();
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == kInvalidSocket) {
        std::println(stderr, "[UDP] socket() failed");
        return false;
    }
    return true;
}

auto UdpSocket::bindPort(u16 port) -> bool {
    if (!isOpen()) {
        std::println(stderr, "[UDP] bindPort(): socket is not open");
        return false;
    }

    int reuse = 1;
#ifdef _WIN32
    setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse),
               sizeof(reuse));
#else
    setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#ifdef SO_REUSEPORT
    setsockopt(socket_, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse));
#endif
#endif

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(socket_, reinterpret_cast<sockaddr *>(&address),
               static_cast<int>(sizeof(address))) != 0) {
        std::println(stderr, "[UDP] bind() failed on port {}", port);
        return false;
    }
    return true;
}

auto UdpSocket::enableBroadcast(bool enabled) -> bool {
    if (!isOpen()) {
        return false;
    }

    const int value = enabled ? 1 : 0;
#ifdef _WIN32
    return setsockopt(socket_, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char *>(&value),
                      sizeof(value)) == 0;
#else
    return setsockopt(socket_, SOL_SOCKET, SO_BROADCAST, &value, sizeof(value)) == 0;
#endif
}

auto UdpSocket::setRecvTimeoutMs(i32 milliseconds) -> bool {
    if (!isOpen()) {
        return false;
    }

#ifdef _WIN32
    const DWORD timeout = static_cast<DWORD>(milliseconds);
    return setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
                      sizeof(timeout)) == 0;
#else
    timeval timeout{};
    timeout.tv_sec = milliseconds / 1000;
    timeout.tv_usec = (milliseconds % 1000) * 1000;
    return setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0;
#endif
}

auto UdpSocket::sendTo(const std::string &ip, u16 port, const std::string &data) const -> bool {
    if (socket_ == kInvalidSocket) {
        return false;
    }

    sockaddr_in target{};
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &target.sin_addr) != 1) {
        std::println(stderr, "[UDP] invalid address: {}", ip);
        return false;
    }

    const int sent =
        ::sendto(socket_, data.data(), static_cast<int>(data.size()), 0,
                 reinterpret_cast<const sockaddr *>(&target), static_cast<int>(sizeof(target)));
    return sent == static_cast<int>(data.size());
}

auto UdpSocket::recvFrom(std::string &outData, std::string &senderIp, u16 &senderPort) -> i32 {
    outData.clear();
    senderIp.clear();
    senderPort = 0;
    if (socket_ == kInvalidSocket) {
        return -1;
    }

    std::string buffer(1024, '\n');
    sockaddr_in sender{};
#ifdef _WIN32
    int senderSize = static_cast<int>(sizeof(sender));
#else
    socklen_t senderSize = static_cast<socklen_t>(sizeof(sender));
#endif
    const int received = ::recvfrom(socket_, buffer.data(), static_cast<int>(buffer.size()), 0,
                                    reinterpret_cast<sockaddr *>(&sender), &senderSize);
    if (received <= 0) {
        return received;
    }

    buffer.resize(static_cast<std::size_t>(received));
    outData = buffer;
    senderPort = ntohs(sender.sin_port);
    std::string ipBuffer(INET_ADDRSTRLEN, '\0');
    if (inet_ntop(AF_INET, &sender.sin_addr, ipBuffer.data(), ipBuffer.size()) != nullptr) {
        senderIp = ipBuffer.c_str();
    }
    return received;
}

auto UdpSocket::close() -> void { closeSocket(socket_); }

auto UdpSocket::isOpen() const -> bool { return socket_ != kInvalidSocket; }
