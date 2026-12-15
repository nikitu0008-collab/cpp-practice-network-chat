#include "Common.hpp"
#include "TcpClient.hpp"
#include "TcpServer.hpp"
#include "UdpSocket.hpp"

#include <atomic>
#include <csignal>
#include <iostream>
#include <print>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {
std::atomic<bool> gRunning{true};

auto signalHandler(int) -> void {
    gRunning.store(false);
}

auto makeDefaultId() -> std::string {
    // Minimal example helper (left intentionally small).
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
#ifdef _WIN32
    const unsigned long pid = static_cast<unsigned long>(::GetCurrentProcessId());
#else
    const unsigned long pid = static_cast<unsigned long>(::getpid());
#endif
    return "id_" + std::to_string(pid) + "_" + std::to_string(ms % 10000);
}
} // namespace

auto main() -> int {
    std::signal(SIGINT, signalHandler);

    if (!netStartup()) {
        std::println(stderr, "Failed to initialize networking (WSAStartup)");
        return 1;
    }

    std::string nick;
    std::string selfId;

    std::print("Nickname: ");
    std::getline(std::cin, nick);
    nick = trim(nick);
    if (nick.empty()) {
        nick = "User";
    }

    std::print("Sender ID (enter to auto-generate): ");
    std::getline(std::cin, selfId);
    selfId = trim(selfId);
    if (selfId.empty()) {
        selfId = makeDefaultId();
    }

    std::cout << "Starting (skeleton) as " << nick << " (" << selfId << ") on port " << kChatPort << "\n";
    std::cout << "Commands: /list, /msg <SENDER_ID> <text>, /exit\n";

    // Base objects (constructors/destructor usage shown via lifecycle).
    UdpSocket udp;
    TcpServer server;
    TcpClient client;

    // Minimal init example (left simple for practice skeleton).
    if (!udp.open()) {
        std::cerr << "UDP open() failed (TODO: implement/setup as needed).\n";
    }
    (void)server;
    (void)client;

    std::string line;
    std::cout << "> " << std::flush;
    while (gRunning.load() && std::getline(std::cin, line)) {
        line = trim(line);
        if (line.empty()) {
            std::cout << "> " << std::flush;
            continue;
        }
        if (line == "/exit") {
            break;
        }
        if (line == "/list") {
            std::cout << "(peer list not implemented in skeleton)\n> " << std::flush;
            continue;
        }
        if (line.rfind("/msg ", 0) == 0) {
            std::cout << "(send message not implemented in skeleton)\n> " << std::flush;
            continue;
        }
        std::cout << "Unknown command. Use /list, /msg <SENDER_ID> <text>, /exit\n> " << std::flush;
    }

    udp.close();
    server.close();
    netCleanup();
    std::println("Bye (skeleton).");
    return 0;
}
