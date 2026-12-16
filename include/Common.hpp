#pragma once

#include <chrono>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

// Простые алиасы типов: чтобы видеть размеры.
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <ws2def.h>
using SocketHandle = SOCKET;
inline constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
inline constexpr SocketHandle kInvalidSocket = -1;
#endif

inline constexpr u16 kChatPort = 49500;
inline constexpr const char* kProto = "ITTOP|1";

struct Peer {
    std::string id;
    std::string nick;
    std::string ip;
    u16 port = kChatPort;
    std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();
};

struct ChatMessage {
    std::string type;     // HELLO, BYE, MSG, ACK
    std::string senderId;
    std::string nick;
    std::string payload;
};

inline auto closeSocket(SocketHandle& s) -> void {
    if (s == kInvalidSocket) return;
#ifdef _WIN32
    ::closesocket(s);
#else
    ::close(s);
#endif
    s = kInvalidSocket;
}

inline auto netStartup() -> bool {
#ifdef _WIN32
    WSADATA wsa{};
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
    return true;
#endif
}

inline auto netCleanup() -> void {
#ifdef _WIN32
    WSACleanup();
#endif
}

inline auto makeMessage(const std::string& type,
                        const std::string& senderId,
                        const std::string& nick,
                        const std::string& payload) -> std::string {
    // ITTOP|1|<TYPE>|<SENDER_ID>|<NICKNAME>|<PAYLOAD>
    std::string msg = std::string(kProto) + "|" + type + "|" + senderId + "|" + nick + "|" + payload;
    if (msg.empty() || msg.back() != '\n') msg.push_back('\n');
    return msg;
}

inline auto parseMessage(const std::string& line, ChatMessage& out) -> bool {
    std::string s = line;
    if (!s.empty() && s.back() == '\r') s.pop_back();
    if (!s.empty() && s.back() == '\n') s.pop_back();

    // Split into 6 parts max: ITTOP|1|TYPE|SENDER_ID|NICK|PAYLOAD(rest)
    std::vector<std::string> parts;
    size_t start = 0;
    for (int i = 0; i < 5; ++i) {
        const size_t pos = s.find('|', start);
        if (pos == std::string::npos) return false;
        parts.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    parts.push_back(s.substr(start)); // payload (may contain '|')

    if (parts.size() != 6) return false;
    if (parts[0] != "ITTOP" || parts[1] != "1") return false;

    out.type = parts[2];
    out.senderId = parts[3];
    out.nick = parts[4];
    out.payload = parts[5];
    return true;
}

inline auto trim(const std::string& s) -> std::string {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    const size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
