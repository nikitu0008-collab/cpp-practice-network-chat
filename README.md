# Сетевой чат (C++)

Учебный проект по практике: децентрализованный чат в локальной сети. Обнаружение узлов идёт
по UDP (широковещательные HELLO/BYE), личные сообщения — по TCP.
Формат протокола: `ITTOP|1|<TYPE>|<SENDER_ID>|<NICKNAME>|<PAYLOAD>`, порт 49500.

## Сборка и запуск

- Поддерживаемая ОС: Windows 10/11 (Winsock2).
- Компилятор: g++ 16.1 (MSYS2 UCRT64, стандарт C++23).
- Сборка:

```bash
g++ -std=c++23 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Common.cpp src/UdpSocket.cpp src/TcpClient.cpp src/TcpServer.cpp src/PeerManager.cpp -o chat_skeleton.exe -lws2_32 -lstdc++exp
```

Флаг `-lstdc++exp` нужен для `std::println` в MinGW GCC.

- Запуск: `.\chat_skeleton.exe` (аргументы командной строки не используются).
  При старте программа спрашивает ник и Sender ID; если ID оставить пустым, он сгенерируется.

## Команды

- `/list` — показать список найденных пользователей (ник, ID, IP:порт);
- `/msg <SENDER_ID> <текст>` — отправить личное сообщение по TCP;
- `/exit` — выход (рассылает BYE и завершает потоки).

## Классы

- `Common.hpp/.cpp` — общие типы и утилиты: алиасы `u8..u64`, `i8..i64`, `SocketHandle`,
  константы `k_chat_port`, `k_proto`, структуры `Peer` и `ChatMessage`, функции `makeMessage`,
  `parseMessage`, `trim`, `closeSocket`, `netStartup`, `netCleanup`, `logLine`, `logError`.
- `UdpSocket` — RAII-обёртка UDP-сокета: `open`, `bindPort`, `enableBroadcast`,
  `setRecvTimeoutMs`, `sendTo`, `recvFrom`, `close`.
- `TcpServer` — RAII-обёртка слушающего TCP-сокета: `listen`, `acceptLoop`, `recvLine`,
  `sendAll`, `handleClient`. На каждого клиента создаётся поток, завершённые потоки подчищаются.
- `TcpClient` — RAII-обёртка TCP-клиента: `connectTo`, `sendAll`, `recvSome`, `recvLine`,
  `sendLine`, `close`. На приём установлен таймаут 3 секунды.
- `PeerManager` — потокобезопасная таблица `{ID -> {Nickname, IP, Port, LastSeen}}` под
  `std::mutex` (`std::lock_guard`): `addOrUpdate`, `remove`, `find`, `snapshot`, `size`,
  `removeStale`.

## Потоки и взаимодействие

- `broadcaster` — каждые 3 секунды отправляет UDP-пакет `ITTOP|1|HELLO|<ID>|<NICK>|` на
  `255.255.255.255:49500` и удаляет пиров, от которых не было пакетов больше 10 секунд.
- `listener` — принимает UDP на порту 49500, разбирает пакет и пропускает свой ID.
  На HELLO добавляет или обновляет пира (IP и порт берутся из `sockaddr_in`), на BYE удаляет.
- `tcp_thread` (`TcpServer::acceptLoop`) — слушает TCP на порту 49500. Для каждого клиента
  запускается отдельный поток: читает строку до `\n`, разбирает сообщение, на MSG выводит его
  в консоль, отправляет `ITTOP|1|ACK|<ID>|<NICK>|\n` и закрывает сокет.
- главный поток — читает команды из консоли. На `/msg` ищет пира в таблице, подключается по TCP,
  отправляет `ITTOP|1|MSG|<ID>|<NICK>|<текст>\n` и ждёт ACK.

## Приёмы

- RAII: сокеты закрываются в деструкторах `UdpSocket`, `TcpServer`, `TcpClient`; в `main`
  прямых вызовов сетевого API нет.
- Мьютексы: `PeerManager` защищает таблицу пиров, `logLine`/`logError` — вывод в консоль.
- Валидация: ник и Sender ID не могут содержать `|`, текст сообщения — `\n` и `\r`.
  Входящие строки без `ITTOP|1`, с нехваткой `|`, пустыми полями или без `\n` отбрасываются.
- Завершение: при `/exit` отправляется BYE, сокеты закрываются, потоки выходят из блокирующих
  вызовов по таймаутам (`SO_RCVTIMEO`) и завершаются.
