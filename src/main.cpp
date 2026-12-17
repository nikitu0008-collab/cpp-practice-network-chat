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

[[nodiscard]]
static auto parsePort(const std::string &text, u16 &out) -> bool {
    try {
        std::size_t parsed = 0;
        const int value = std::stoi(text, &parsed);
        if (parsed != text.size() || value < 1 || value > 65535) {
            return false;
        }
        out = static_cast<u16>(value);
        return true;
    } catch (...) {
        return false;
    }
}

auto main(int argc, char **argv) -> int {
    u16 tcpPort = kChatPort;
    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];
        if (arg == "--port") {
            if (i + 1 >= argc || !parsePort(argv[i + 1], tcpPort)) {
                std::println(stderr, "Usage: {} [--port <1-65535>]", argv[0]);
                return 1;
            }
            i++;
        } else if (arg.rfind("--port=", 0) == 0) {
            if (!parsePort(arg.substr(7), tcpPort)) {
                std::println(stderr, "Usage: {} [--port <1-65535>]", argv[0]);
                return 1;
            }
        } else {
            std::println(stderr, "Unknown argument: {}", arg);
            std::println(stderr, "Usage: {} [--port <1-65535>]", argv[0]);
            return 1;
        }
    }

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

    std::println("Starting as {} ({}) on TCP port {}, UDP discovery port {}", nick, selfId, tcpPort,
                 kChatPort);
    std::println("Commands: /list, /msg <SENDER_ID> <text>, /exit");

    UdpSocket udp;
    TcpServer server;
    TcpClient client;
    PeerManager peers;

    if (!udp.open()) {
        std::println(stderr, "[UDP] open() failed");
    } else if (!udp.enableBroadcast(true)) {
        std::println(stderr, "[UDP] enableBroadcast() failed");
    } else if (!udp.bindPort(kChatPort)) {
        std::println(stderr, "[UDP] bindPort() failed on port {}", kChatPort);
    } else if (!udp.setRecvTimeoutMs(500)) {
        std::println(stderr, "[UDP] setRecvTimeoutMs() failed");
    }

    if (!server.listen(tcpPort)) {
        std::println(stderr, "[TCP] listen() failed on port {}", tcpPort);
    }

    std::thread broadcaster([&]() -> void {
        const std::string broadcastAddress = "255.255.255.255";
        const std::string announce = makeMessage("HELLO", selfId, nick, std::to_string(tcpPort));
        constexpr auto kCleanupInterval = std::chrono::seconds(10);
        auto lastCleanup = std::chrono::steady_clock::now();
        bool warned = false;

        while (gRunning.load()) {
            if (!udp.sendTo(broadcastAddress, kChatPort, announce) && !warned) {
                std::println(stderr, "[UDP] broadcast failed");
                warned = true;
            }

            const auto now = std::chrono::steady_clock::now();
            if (now - lastCleanup >= kCleanupInterval) {
                const std::size_t removed = peers.removeStale(kCleanupInterval);
                if (removed > 0) {
                    std::println("[UDP] removed {} stale peer(s)", removed);
                }
                lastCleanup = now;
            }

            for (int i = 0; i < 30 && gRunning.load(); i++) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    });

    std::thread listener([&]() -> void {
        while (gRunning.load()) {
            std::string data, senderIp;
            u16 senderPort = 0;
            const i32 n = udp.recvFrom(data, senderIp, senderPort);
            if (n <= 0) {
                if (!udp.isOpen()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                continue;
            }

            ChatMessage msg;
            if (!parseMessage(data, msg) || msg.type != "HELLO" || msg.senderId == selfId) {
                continue;
            }

            u16 peerPort = kChatPort;
            if (!parsePort(msg.payload, peerPort)) {
                peerPort = senderPort != 0 ? senderPort : kChatPort;
            }

            Peer peer;
            peer.id = msg.senderId;
            peer.nick = msg.nick;
            peer.ip = senderIp;
            peer.port = peerPort;
            const bool isNew = !peers.find(msg.senderId).has_value();
            peers.addOrUpdate(peer);
            if (isNew) {
                std::println("[UDP] discovered {} ({}) at {}:{}", peer.nick, peer.id, peer.ip,
                             peer.port);
            }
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
