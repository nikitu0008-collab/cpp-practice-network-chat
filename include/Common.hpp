#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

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
constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
constexpr SocketHandle kInvalidSocket = -1;
#endif

constexpr u16 kChatPort = 49500;
constexpr std::string_view kProto = "ITTOP|1";

struct Peer {
    std::string id, nick, ip;
    u16 port = kChatPort;
    std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();
};

struct ChatMessage {
    std::string type, senderId, nick, payload;
};

auto closeSocket(SocketHandle& s) -> void;
auto netStartup() -> bool;
auto netCleanup() -> void;

auto makeMessage(const std::string& type,
                 const std::string& senderId,
                 const std::string& nick,
                 const std::string& payload) -> std::string;
auto parseMessage(const std::string& line, ChatMessage& out) -> bool;
auto trim(const std::string& s) -> std::string;
