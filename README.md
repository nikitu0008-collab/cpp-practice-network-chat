# C++ Practice (Network chat) — skeleton

Учебная заготовка (минимум): классы, конструкторы/деструкторы и небольшая каркасная часть для демонстрации структуры проекта.

> Полная реализация сетевого чата сокращена до skeleton (TODO) — это ожидаемо для учебной практики.

## Структура
- `include/` — заголовки (`Common.hpp`, `UdpSocket.hpp`, `TcpClient.hpp`, `TcpServer.hpp`)
- `src/` — реализация (`main.cpp`, `UdpSocket.cpp`, `TcpClient.cpp`, `TcpServer.cpp`)

## Сборка (пример, Windows + MinGW g++)
Нужен C++23 и линковка с Winsock (`-lws2_32`):

```bash
g++ -std=c++23 -Iinclude src/main.cpp src/UdpSocket.cpp src/TcpClient.cpp src/TcpServer.cpp -o chat_skeleton -lws2_32
```

## Примечание
В коде могут встречаться `TODO` — это нормально для учебного скелета.
