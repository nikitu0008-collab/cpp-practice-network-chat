#include "Common.hpp"
#include "PeerManager.hpp"
#include "TcpClient.hpp"
#include "TcpServer.hpp"
#include "UdpSocket.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

std::atomic<bool> gRunning{true};

// Мьютекс консольного вывода (ТЗ: потокобезопасность).
std::mutex gConsoleMutex;

auto signalHandler(int) -> void {
    gRunning.store(false);
}

auto printLine(const std::string& text) -> void {
    std::lock_guard<std::mutex> lock(gConsoleMutex);
    std::cout << text << '\n' << std::flush;
}

// Формат SenderID по ТЗ: <Курс><Группа><Номер_по_журналу>, например 1205.
// Здесь — простая генерация для локального теста двух копий на одном ПК.
auto makeDefaultId() -> std::string {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
#ifdef _WIN32
    const unsigned long pid = static_cast<unsigned long>(::GetCurrentProcessId());
#else
    const unsigned long pid = static_cast<unsigned long>(::getpid());
#endif
    return "1205_" + std::to_string(pid) + "_" + std::to_string(ms % 10000);
}

} // namespace

auto main() -> int {
    std::signal(SIGINT, signalHandler);

    if (!netStartup()) {
        std::cerr << "Failed to initialize networking (WSAStartup)\n";
        return 1;
    }

    std::string nick;
    std::string selfId;

    std::cout << "Nickname: " << std::flush;
    std::getline(std::cin, nick);
    nick = trim(nick);
    if (nick.empty()) {
        nick = "User";
    }

    std::cout << "Sender ID (enter to auto-generate): " << std::flush;
    std::getline(std::cin, selfId);
    selfId = trim(selfId);
    if (selfId.empty()) {
        selfId = makeDefaultId();
    }

    std::cout << "Starting (skeleton) as " << nick << " (" << selfId << ") on port " << kChatPort << "\n";
    std::cout << "Commands: /list, /msg <SENDER_ID> <text>, /exit\n";

    // Основные объекты программы (RAII: деструкторы закрывают сокеты).
    UdpSocket udp;
    TcpServer server;
    TcpClient client; // используется для отправки личных сообщений
    PeerManager peers;

    if (!udp.open()) {
        std::cerr << "[UDP] open() failed\n";
    } else if (!udp.bindPort(kChatPort)) {
        std::cout << "[UDP] bindPort() is not implemented yet (TODO)\n";
    }

    if (!server.listen(kChatPort)) {
        std::cout << "[TCP] listen() is not implemented yet (TODO)\n";
    }

    // Поток 1: UdpBroadcaster — раз в 3 секунды шлёт HELLO на 255.255.255.255:49500.
    std::thread broadcaster([&] {
        while (gRunning.load()) {
            // TODO: udp.sendTo("255.255.255.255", kChatPort, makeMessage("HELLO", selfId, nick, ""));
            std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        }
        // TODO: при выходе отправить BYE.
    });

    // Поток 2: UdpListener — принимает HELLO/BYE, обновляет таблицу пиров.
    std::thread listener([&] {
        while (gRunning.load()) {
            std::string data;
            std::string senderIp;
            uint16_t senderPort = 0;
            const int n = udp.recvFrom(data, senderIp, senderPort);
            if (n <= 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            // TODO: parseMessage(), отбросить пакеты со своим selfId,
            // обновить peers (HELLO) или удалить пира (BYE).
        }
    });

    // Поток 3: TcpServer — accept(), чтение строки до \n, вывод, ACK.
    std::thread tcpThread([&] { server.acceptLoop(gRunning, peers, selfId, nick); });

    // Поток 4 (главный): консольные команды.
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
            const auto list = peers.snapshot();
            if (list.empty()) {
                printLine("No peers discovered yet");
            } else {
                printLine("Known peers:");
                for (const auto& p : list) {
                    printLine(" - " + p.nick + " | id=" + p.id + " | " + p.ip + ":" + std::to_string(p.port));
                }
            }
            std::cout << "> " << std::flush;
            continue;
        }
        if (line.rfind("/msg ", 0) == 0) {
            // TODO: разобрать <SENDER_ID> <текст>, найти пира и отправить MSG по TCP.
            printLine("(send message not implemented in skeleton)");
            std::cout << "> " << std::flush;
            continue;
        }
        printLine("Unknown command. Use /list, /msg <SENDER_ID> <text>, /exit");
        std::cout << "> " << std::flush;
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
