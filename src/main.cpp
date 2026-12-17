#include "../include/Common.hpp"
#include "../include/PeerManager.hpp"
#include "../include/TcpClient.hpp"
#include "../include/TcpServer.hpp"
#include "../include/UdpSocket.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <print>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

std::atomic<bool> gRunning{true};
std::mutex gConsoleMutex;

static auto signalHandler(int) -> void { gRunning.store(false); }

static auto printLine(std::string_view text) noexcept -> void {
    gConsoleMutex.lock();
    std::println("{}", text);
    gConsoleMutex.unlock();
}

[[nodiscard]]
static auto makeDefaultId() -> std::string {
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    const std::chrono::milliseconds ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    const long long msValue = ms.count();
#ifdef _WIN32
    const unsigned long pid = static_cast<unsigned long>(::GetCurrentProcessId());
#else
    const unsigned long pid = static_cast<unsigned long>(::getpid());
#endif
    // "1205_" — префикс группы из ТЗ; pid + полный timestamp дают уникальность
    return "1205_" + std::to_string(pid) + "_" + std::to_string(msValue);
}

auto main() -> int {
    std::signal(SIGINT, signalHandler);

    if (!netStartup()) {
        std::println(stderr, "Failed to initialize networking (WSAStartup)");
        return 1;
    }

    std::string nick, selfId;

    std::print("Nickname: ");
    std::cout.flush();
    std::getline(std::cin, nick);
    nick = trim(nick);
    if (nick.empty()) {
        nick = "User";
    }

    std::print("Sender ID (enter to auto-generate): ");
    std::cout.flush();
    std::getline(std::cin, selfId);
    selfId = trim(selfId);
    if (selfId.empty()) {
        selfId = makeDefaultId();
    }

    std::println("Starting (skeleton) as {} ({}) on port {}", nick, selfId, kChatPort);
    std::println("Commands: /list, /msg <SENDER_ID> <text>, /exit");

    UdpSocket udp;
    TcpServer server;
    TcpClient client;
    PeerManager peers;

    if (!udp.open()) {
        std::println(stderr, "[UDP] open() failed");
    } else if (!udp.bindPort(kChatPort)) {
        std::println("[UDP] bindPort() is not implemented yet");
    }

    if (!server.listen(kChatPort)) {
        std::println("[TCP] listen() is not implemented yet");
    }

    std::thread broadcaster([&]() -> void {
        while (gRunning.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        }
    });

    std::thread listener([&]() -> void {
        while (gRunning.load()) {
            std::string data, senderIp;
            u16 senderPort = 0;
            const i32 n = udp.recvFrom(data, senderIp, senderPort);
            if (n <= 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            std::println("[UDP] recv {} bytes from {}:{}", n, senderIp, senderPort);
        }
    });

    std::thread tcpThread([&]() -> void { server.acceptLoop(gRunning, peers, selfId, nick); });

    std::string line;
    std::print("> ");
    std::cout.flush();
    while (gRunning.load() && std::getline(std::cin, line)) {
        line = trim(line);
        if (line.empty()) {
            std::print("> ");
            std::cout.flush();
            continue;
        }
        if (line == "/exit") {
            break;
        }
        if (line == "/list") {
            const std::vector<Peer> list = peers.snapshot();
            if (list.empty()) {
                printLine("No peers discovered yet");
            } else {
                printLine("Known peers:");
                for (std::size_t i = 0; i < list.size(); i++) {
                    const Peer &p = list.at(i);
                    printLine(" - " + p.nick + " | id=" + p.id + " | " + p.ip + ":" +
                              std::to_string(p.port));
                }
            }
            std::print("> ");
            std::cout.flush();
            continue;
        }
        if (line.rfind("/msg ", 0) == 0) {
            std::println("[TCP] client ready={}, send not implemented", client.isOpen());
            std::print("> ");
            std::cout.flush();
            continue;
        }
        printLine("Unknown command. Use /list, /msg <SENDER_ID> <text>, /exit");
        std::print("> ");
        std::cout.flush();
    }

    gRunning.store(false);
    udp.close();
    server.close();

    if (broadcaster.joinable()) {
        broadcaster.join();
    }
    if (listener.joinable()) {
        listener.join();
    }
    if (tcpThread.joinable()) {
        tcpThread.join();
    }

    netCleanup();
    printLine("Bye.");
    return EXIT_SUCCESS;
}
