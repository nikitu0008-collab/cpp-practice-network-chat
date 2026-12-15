#pragma once

#include "Common.hpp"

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Потокобезопасный менеджер активных пиров.
// По ТЗ: таблица {SenderID -> {Nickname, IP, LastSeen}}, доступ к ней
// защищён std::mutex, "мёртвые" пиры (нет пакетов > 10 с) удаляются.
class PeerManager {
  public:
    PeerManager() = default;

    PeerManager(const PeerManager &) = delete;
    PeerManager &operator=(const PeerManager &) = delete;

    // Добавить нового пира или обновить данные существующего.
    void addOrUpdate(const Peer &peer);

    // Удалить пира по SenderID (например, по UDP-пакету BYE).
    bool remove(const std::string &id);

    // Найти пира по SenderID (копия, чтобы не держать мьютекс).
    std::optional<Peer> find(const std::string &id) const;

    // Снимок таблицы для вывода в консоль (/list).
    std::vector<Peer> snapshot() const;

    std::size_t size() const;

    // TODO: реализовать удаление пиров, от которых не было пакетов
    // дольше maxAge (по ТЗ — 10 секунд). Сейчас заглушка.
    std::size_t removeStale(std::chrono::seconds maxAge = std::chrono::seconds(10));

  private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Peer> peers_;
};
