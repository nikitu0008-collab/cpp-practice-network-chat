# C++ Practice (Network chat) — skeleton

Учебная заготовка (минимум): классы, конструкторы/деструкторы и небольшая каркасная часть для демонстрации структуры проекта.

> Полная реализация сетевого чата сокращена до skeleton (TODO) — это ожидаемо для учебной практики.

## Структура
- `include/` — заголовки (`Common.hpp`, `PeerManager.hpp`, `UdpSocket.hpp`, `TcpClient.hpp`, `TcpServer.hpp`)
- `src/` — реализация (`main.cpp`, `Common.cpp`, `PeerManager.cpp`, `UdpSocket.cpp`, `TcpClient.cpp`, `TcpServer.cpp`)

## Архитектура (по ТЗ)
- `UdpSocket` — RAII-обёртка UDP-сокета (bind/recvfrom/sendto/close).
- `TcpServer` — RAII-обёртка слушающего TCP-сокета (listen/accept/recv/send/close).
- `TcpClient` — RAII-обёртка клиентского TCP-сокета (connect/send/close).
- `PeerManager` — потокобезопасная таблица активных пиров `{SenderID → {Nickname, IP, LastSeen}}` под `std::mutex`.
- `main` — консольный интерфейс (`/list`, `/msg`, `/exit`) и запуск потоков: UdpBroadcaster, UdpListener, TcpServer, главный.

## Сборка (пример, Windows + MinGW g++)
Нужен C++23 и линковка с Winsock (`-lws2_32`); для `std::println` в MSYS2/MinGW GCC может понадобиться `-lstdc++exp`:

```bash
g++ -std=c++23 -Iinclude src/main.cpp src/Common.cpp src/UdpSocket.cpp src/TcpClient.cpp src/TcpServer.cpp src/PeerManager.cpp -o chat_skeleton -lws2_32 -lstdc++exp
```

## Примечание
В коде могут встречаться `TODO` — это нормально для учебного скелета.
