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

std::atomic<bool> g_running{true};
std::mutex g_console_mutex;

static auto signalHandler(int) -> void { g_running.store(false); }

static auto printLine(std::string_view text) noexcept -> void {
    g_console_mutex.lock();
    std::println("{}", text);
    g_console_mutex.unlock();
}

[[nodiscard]]
static auto makeDefaultId() -> std::string {
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    const std::chrono::milliseconds ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    const long long ms_value = ms.count();
#ifdef _WIN32
    const unsigned long pid = static_cast<unsigned long>(::GetCurrentProcessId());
#else
    const unsigned long pid = static_cast<unsigned long>(::getpid());
#endif
    // "1205_" — префикс группы из ТЗ; pid + полный timestamp дают уникальность
    return "1205_" + std::to_string(pid) + "_" + std::to_string(ms_value);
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

auto main() -> int {
    std::signal(SIGINT, signalHandler);

    if (!netStartup()) {
        std::println(stderr, "Failed to initialize networking (WSAStartup)");
        return 1;
    }

    std::string nick, self_id;

    std::print("Nickname: ");
    std::cout.flush();
    std::getline(std::cin, nick);
    nick = trim(nick);
    if (nick.empty()) {
        nick = "User";
    }

    std::print("Sender ID (enter to auto-generate): ");
    std::cout.flush();
    std::getline(std::cin, self_id);
    self_id = trim(self_id);
    if (self_id.empty()) {
        self_id = makeDefaultId();
    }

    std::println("Starting as {} ({}) on port {}", nick, self_id, k_chat_port);
    std::println("Commands: /list, /msg <SENDER_ID> <text>, /exit");

    UdpSocket udp;
    TcpServer server;
    TcpClient client;
    PeerManager peers;

    if (!udp.open()) {
        std::println(stderr, "[UDP] open() failed");
    } else if (!udp.enableBroadcast(true)) {
        std::println(stderr, "[UDP] enableBroadcast() failed");
    } else if (!udp.bindPort(k_chat_port)) {
        std::println(stderr, "[UDP] bindPort() failed on port {}", k_chat_port);
    } else if (!udp.setRecvTimeoutMs(500)) {
        std::println(stderr, "[UDP] setRecvTimeoutMs() failed");
    }

    if (!server.listen(k_chat_port)) {
        std::println(stderr, "[TCP] listen() failed on port {}", k_chat_port);
    }

    std::thread broadcaster([&]() -> void {
        const std::string broadcast_address = "255.255.255.255";
        const std::string announce =
            makeMessage("HELLO", self_id, nick, std::to_string(k_chat_port));
        constexpr auto k_cleanup_interval = std::chrono::seconds(10);
        auto last_cleanup = std::chrono::steady_clock::now();
        bool warned = false;

        while (g_running.load()) {
            if (!udp.sendTo(broadcast_address, k_chat_port, announce) && !warned) {
                std::println(stderr, "[UDP] broadcast failed");
                warned = true;
            }

            const auto now = std::chrono::steady_clock::now();
            if (now - last_cleanup >= k_cleanup_interval) {
                const std::size_t removed = peers.removeStale(k_cleanup_interval);
                if (removed > 0) {
                    std::println("[UDP] removed {} stale peer(s)", removed);
                }
                last_cleanup = now;
            }

            for (int i = 0; i < 30 && g_running.load(); i++) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    });

    std::thread listener([&]() -> void {
        while (g_running.load()) {
            std::string data, sender_ip;
            u16 sender_port = 0;
            const i32 n = udp.recvFrom(data, sender_ip, sender_port);
            if (n <= 0) {
                if (!udp.isOpen()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                continue;
            }

            ChatMessage msg;
            if (!parseMessage(data, msg) || msg.type != "HELLO" || msg.sender_id == self_id) {
                continue;
            }

            u16 peer_port = k_chat_port;
            if (!parsePort(msg.payload, peer_port)) {
                peer_port = sender_port != 0 ? sender_port : k_chat_port;
            }

            Peer peer;
            peer.id = msg.sender_id;
            peer.nick = msg.nick;
            peer.ip = sender_ip;
            peer.port = peer_port;
            const bool is_new = !peers.find(msg.sender_id).has_value();
            peers.addOrUpdate(peer);
            if (is_new) {
                std::println("[UDP] discovered {} ({}) at {}:{}", peer.nick, peer.id, peer.ip,
                             peer.port);
            }
        }
    });

    std::thread tcp_thread([&]() -> void { server.acceptLoop(g_running, peers, self_id, nick); });

    std::string line;
    std::print("> ");
    std::cout.flush();
    while (g_running.load() && std::getline(std::cin, line)) {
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

    g_running.store(false);
    udp.close();
    server.close();

    if (broadcaster.joinable()) {
        broadcaster.join();
    }
    if (listener.joinable()) {
        listener.join();
    }
    if (tcp_thread.joinable()) {
        tcp_thread.join();
    }

    netCleanup();
    printLine("Bye.");
    return EXIT_SUCCESS;
}
