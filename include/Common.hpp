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

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2def.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
constexpr SocketHandle k_invalid_socket = INVALID_SOCKET;

constexpr u16 k_chat_port = 49500;
constexpr std::string_view k_proto = "ITTOP|1";

struct Peer {
    std::string id, nick, ip;
    u16 port = k_chat_port;
    std::chrono::steady_clock::time_point last_seen = std::chrono::steady_clock::now();
};

struct ChatMessage {
    std::string type, sender_id, nick, payload;
};

auto closeSocket(SocketHandle &s) -> void;
[[nodiscard]]
auto netStartup() -> bool;
auto netCleanup() -> void;

[[nodiscard]]
auto makeMessage(const std::string &type, const std::string &sender_id, const std::string &nick,
                 const std::string &payload) -> std::string;
[[nodiscard]]
auto parseMessage(const std::string &line, ChatMessage &out) -> bool;
[[nodiscard]]
auto trim(const std::string &s) -> std::string;
auto logLine(const std::string &text) -> void;
auto logError(const std::string &text) -> void;
