#include "../include/Common.hpp"

#include <mutex>
#include <print>
#include <vector>
#include <winsock2.h>

namespace {
std::mutex g_log_mutex;
}

auto closeSocket(SocketHandle &s) -> void {
    if (s == k_invalid_socket) {
        return;
    }
    ::closesocket(s);
    s = k_invalid_socket;
}

[[nodiscard]]
auto netStartup() -> bool {
    WSADATA wsa{};
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
}

auto netCleanup() -> void { WSACleanup(); }

[[nodiscard]]
auto makeMessage(const std::string &type, const std::string &sender_id, const std::string &nick,
                 const std::string &payload) -> std::string {
    return std::string(k_proto) + "|" + type + "|" + sender_id + "|" + nick + "|" + payload;
}

[[nodiscard]]
auto parseMessage(const std::string &line, ChatMessage &out) -> bool {
    std::string s = line;
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    if (!s.empty() && s.back() == '\n') {
        s.pop_back();
    }

    std::vector<std::string> parts;
    std::size_t start = 0;
    for (size_t i = 0; i < 5; i++) {
        const std::size_t pos = s.find('|', start);
        if (pos == std::string::npos) {
            return false;
        }
        parts.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    parts.push_back(s.substr(start));

    if (parts.size() != 6) {
        return false;
    }
    if (parts.at(0) != "ITTOP" || parts.at(1) != "1") {
        return false;
    }

    out.type = parts.at(2);
    out.sender_id = parts.at(3);
    out.nick = parts.at(4);
    out.payload = parts.at(5);
    if (out.type.empty() || out.sender_id.empty() || out.nick.empty()) {
        return false;
    }
    return true;
}

[[nodiscard]]
auto trim(const std::string &s) -> std::string {
    const std::size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) {
        return {};
    }
    const std::size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

auto logLine(const std::string &text) -> void {
    std::lock_guard<std::mutex> lock(g_log_mutex);
    std::println("{}", text);
}

auto logError(const std::string &text) -> void {
    std::lock_guard<std::mutex> lock(g_log_mutex);
    std::println(stderr, "{}", text);
}
