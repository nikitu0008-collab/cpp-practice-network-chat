#include "../include/Common.hpp"

#include <vector>

auto closeSocket(SocketHandle& s) -> void {
    if (s == kInvalidSocket) {
        return;
    }
#ifdef _WIN32
    ::closesocket(s);
#else
    ::close(s);
#endif
    s = kInvalidSocket;
}

auto netStartup() -> bool {
#ifdef _WIN32
    WSADATA wsa{};
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
    return true;
#endif
}

auto netCleanup() -> void {
#ifdef _WIN32
    WSACleanup();
#endif
}

auto makeMessage(const std::string& type,
                 const std::string& senderId,
                 const std::string& nick,
                 const std::string& payload) -> std::string {
    std::string msg = std::string(kProto) + "|" + type + "|" + senderId + "|" + nick + "|" + payload;
    if (msg.empty() || msg.back() != '\n') {
        msg.push_back('\n');
    }
    return msg;
}

auto parseMessage(const std::string& line, ChatMessage& out) -> bool {
    std::string s = line;
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    if (!s.empty() && s.back() == '\n') {
        s.pop_back();
    }

    std::vector<std::string> parts;
    std::size_t start = 0;
    for (int i = 0; i < 5; i++) {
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
    out.senderId = parts.at(3);
    out.nick = parts.at(4);
    out.payload = parts.at(5);
    return true;
}

auto trim(const std::string& s) -> std::string {
    const std::size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) {
        return {};
    }
    const std::size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
