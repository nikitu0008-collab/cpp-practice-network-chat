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
#include <optional>
#include <print>
#include <string>
#include <thread>

#include <windows.h>

std::atomic<bool> g_running{true};
static auto signalHandler(int) -> void { g_running.store(false); }

[[nodiscard]]
static auto makeDefaultId() -> std::string {
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    const std::chrono::milliseconds ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    const long long ms_value = ms.count();
    const unsigned long pid = static_cast<unsigned long>(::GetCurrentProcessId());
    // "1205_" — префикс группы из ТЗ; pid + полный timestamp дают уникальность
    return "1205_" + std::to_string(pid) + "_" + std::to_string(ms_value);
}

auto main() -> int {
    std::signal(SIGINT, signalHandler);

    if (!netStartup()) {
        logError("Failed to initialize networking (WSAStartup)");
        return 1;
    }

    std::string nick, self_id;

    while (true) {
        std::print("Nickname: ");
        std::cout.flush();
        if (!std::getline(std::cin, nick)) {
            netCleanup();
            return 1;
        }
        nick = trim(nick);
        if (nick.empty()) {
            nick = "User";
        }
        if (nick.find('|') != std::string::npos) {
            logError("Nickname must not contain '|'");
            continue;
        }
        break;
    }

    while (true) {
        std::print("Sender ID (enter to auto-generate): ");
        std::cout.flush();
        if (!std::getline(std::cin, self_id)) {
            netCleanup();
            return 1;
        }
        self_id = trim(self_id);
        if (self_id.empty()) {
            self_id = makeDefaultId();
            break;
        }
        if (self_id.find('|') != std::string::npos || self_id.find(' ') != std::string::npos) {
            logError("Sender ID must not contain '|' or spaces");
            continue;
        }
        break;
    }

    logLine("Starting as " + nick + " (" + self_id + ") on port " + std::to_string(k_chat_port));
    logLine("Commands: /list, /msg <SENDER_ID> <text>, /exit");

    UdpSocket udp;
    TcpServer server;
    PeerManager peers;

    if (!udp.open()) {
        logError("[UDP] open() failed");
    } else if (!udp.enableBroadcast(true)) {
        logError("[UDP] enableBroadcast() failed");
    } else if (!udp.bindPort(k_chat_port)) {
        logError("[UDP] bindPort() failed on port " + std::to_string(k_chat_port));
    } else if (!udp.setRecvTimeoutMs(500)) {
        logError("[UDP] setRecvTimeoutMs() failed");
    }

    if (!server.listen(k_chat_port)) {
        logError("[TCP] listen() failed on port " + std::to_string(k_chat_port));
    }

    const std::string broadcast_address = "255.255.255.255";
    std::thread broadcaster([&]() -> void {
        const std::string announce = makeMessage("HELLO", self_id, nick, "");
        constexpr auto k_cleanup_interval = std::chrono::seconds(10);
        auto last_cleanup = std::chrono::steady_clock::now();
        bool warned = false;

        while (g_running.load()) {
            if (!udp.sendTo(broadcast_address, k_chat_port, announce) && !warned) {
                logError("[UDP] broadcast failed");
                warned = true;
            }

            const auto now = std::chrono::steady_clock::now();
            if (now - last_cleanup >= k_cleanup_interval) {
                const std::size_t removed = peers.removeStale(k_cleanup_interval);
                if (removed > 0) {
                    logLine("[UDP] removed " + std::to_string(removed) + " stale peer(s)");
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
            if (!parseMessage(data, msg) || msg.sender_id == self_id) {
                continue;
            }

            if (msg.type == "BYE") {
                if (peers.remove(msg.sender_id)) {
                    logLine("[UDP] peer left: " + msg.nick + " (" + msg.sender_id + ")");
                }
                continue;
            }
            if (msg.type != "HELLO") {
                continue;
            }

            Peer peer;
            peer.id = msg.sender_id;
            peer.nick = msg.nick;
            peer.ip = sender_ip;
            peer.port = sender_port != 0 ? sender_port : k_chat_port;
            const bool is_new = !peers.find(msg.sender_id).has_value();
            peers.addOrUpdate(peer);
            if (is_new) {
                logLine("[UDP] discovered " + peer.nick + " (" + peer.id + ") at " + peer.ip +
                        ":" + std::to_string(peer.port));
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
                logLine("No peers discovered yet");
            } else {
                logLine("Known peers:");
                for (std::size_t i = 0; i < list.size(); i++) {
                    const Peer &p = list.at(i);
                    logLine(" - " + p.nick + " | id=" + p.id + " | " + p.ip + ":" +
                              std::to_string(p.port));
                }
            }
            std::print("> ");
            std::cout.flush();
            continue;
        }
        if (line.rfind("/msg ", 0) == 0) {
            const std::size_t space = line.find(' ', 5);
            if (space == std::string::npos) {
                logLine("Usage: /msg <SENDER_ID> <text>");
            } else {
                const std::string target_id = line.substr(5, space - 5);
                const std::string text = trim(line.substr(space + 1));
                if (target_id.empty() || text.empty()) {
                    logLine("Usage: /msg <SENDER_ID> <text>");
                } else if (text.find('\n') != std::string::npos ||
                           text.find('\r') != std::string::npos) {
                    logLine("Message text must not contain newline");
                } else if (target_id == self_id) {
                    logLine("Cannot send a message to yourself");
                } else {
                    const std::optional<Peer> peer = peers.find(target_id);
                    if (!peer.has_value()) {
                        logLine("Peer not found: " + target_id);
                    } else {
                        TcpClient msg_client;
                        if (!msg_client.connectTo(peer->ip, peer->port)) {
                            logError("[TCP] failed to connect to " + peer->ip + ":" +
                                     std::to_string(peer->port));
                        } else if (!msg_client.sendAll(
                                       makeMessage("MSG", self_id, nick, text) + "\n")) {
                            logError("[TCP] failed to send message to " + peer->nick);
                        } else {
                            std::string reply;
                            ChatMessage ack;
                            if (msg_client.recvLine(reply) && parseMessage(reply, ack) &&
                                ack.type == "ACK") {
                                logLine("[TCP] ACK from " + ack.nick + " (" + ack.sender_id +
                                          ")");
                            } else {
                                logError("[TCP] no ACK from " + peer->nick);
                            }
                        }
                    }
                }
            }
            std::print("> ");
            std::cout.flush();
            continue;
        }
        logLine("Unknown command. Use /list, /msg <SENDER_ID> <text>, /exit");
        std::print("> ");
        std::cout.flush();
    }

    g_running.store(false);
    if (!udp.sendTo(broadcast_address, k_chat_port, makeMessage("BYE", self_id, nick, ""))) {
        logError("[UDP] failed to send BYE");
    }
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
    logLine("Bye.");
    return EXIT_SUCCESS;
}
