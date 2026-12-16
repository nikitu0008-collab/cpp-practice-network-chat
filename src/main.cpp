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

// Мьютекс консольного вывода (чтобы потоки не перемешивали строки).
std::mutex gConsoleMutex;

static auto signalHandler(int) -> void { gRunning.store(false); }

static auto printLine(std::string_view text) noexcept -> void {
    std::lock_guard<std::mutex> lock(gConsoleMutex);
    std::println("{}", text);
}

// Генерация SenderID по схеме: <имя><Группа><номер_в_группе>, например 1205.
// Здесь — простая версия для локальной отладки: pid + время (мс).
[[nodiscard]]
static auto makeDefaultId() -> std::string {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
#ifdef _WIN32
    const unsigned long pid = static_cast<unsigned long>(::GetCurrentProcessId());
#else
    const unsigned long pid = static_cast<unsigned long>(::getpid());
#endif
    return "1205_" + std::to_string(pid) + "_" + std::to_string(ms % 10000);
}

auto main() -> int {
    std::signal(SIGINT, signalHandler);

    if (!netStartup()) {
        std::println(stderr, "Failed to initialize networking (WSAStartup)");
        return 1;
    }

    std::string nick;
    std::string selfId;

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

    // Владеющие объекты ресурсов (RAII: деструкторы закроют сокеты).
    UdpSocket udp;
    TcpServer server;
    TcpClient client; // Используется для отправки личных сообщений
    PeerManager peers;

    if (!udp.open()) {
        std::cerr << "[UDP] open() failed\n";
    } else if (!udp.bindPort(kChatPort)) {
        std::println("[UDP] bindPort() is not implemented yet (TODO)");
    }

    if (!server.listen(kChatPort)) {
        std::println("[TCP] listen() is not implemented yet (TODO)");
    }

    // Поток 1: UdpBroadcaster — раз в 3 секунды шлёт HELLO на 255.255.255.255:49500.
    std::thread broadcaster([&]() -> void {
        while (gRunning.load()) {
            // TODO: udp.sendTo("255.255.255.255", kChatPort, makeMessage("HELLO", selfId, nick, ""));
            std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        }
        // TODO: при выходе отправить BYE.
    });

    // Поток 2: UdpListener — принимает HELLO/BYE, обновляет таблицу пиров.
    std::thread listener([&]() -> void {
        while (gRunning.load()) {
            std::string data;
            std::string senderIp;
            u16 senderPort = 0;
            const i32 n = udp.recvFrom(data, senderIp, senderPort);
            if (n <= 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            // TODO: parseMessage(), отбросить пакеты от selfId,
            // обновить peers (HELLO) или удалить пира (BYE).
            std::println("[UDP] recv {} bytes from {}:{} (parse TODO)", n, senderIp, senderPort);
        }
    });

    // Поток 3: TcpServer — accept(), чтение строки до \n, вывод, ACK.
    std::thread tcpThread([&]() -> void { server.acceptLoop(gRunning, peers, selfId, nick); });

    // Поток 4 (главный): консольные команды.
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
                for (const Peer& p : list) {
                    printLine(" - " + p.nick + " | id=" + p.id + " | " + p.ip + ":" +
                              std::to_string(p.port));
                }
            }
            std::print("> ");
            std::cout.flush();
            continue;
        }
        if (line.rfind("/msg ", 0) == 0) {
            // TODO: разобрать <SENDER_ID> <текст>, найти пира и отправить MSG по TCP.
            // Пример будущего вызова: TcpClient::sendLine(peer.ip, peer.port, makeMessage(...));
            std::println("[TCP] client ready={}, send not implemented in skeleton", client.isOpen());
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
    printLine("Bye (skeleton).");
    return EXIT_SUCCESS;
}
