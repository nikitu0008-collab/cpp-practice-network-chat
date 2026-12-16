#pragma once

#include "Common.hpp"

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Потокобезопасная таблица пиров.
// Модель: таблица {SenderID -> {Nickname, IP, LastSeen}}, доступ под std::mutex,
// "устаревшие" пиры (не видели > 10 с) удаляются.
class PeerManager {
public:
    PeerManager() = default;

    PeerManager(const PeerManager&) = delete;
    auto operator=(const PeerManager&) -> PeerManager& = delete;

    // Добавить нового пира или обновить существующего.
    auto addOrUpdate(const Peer& peer) -> void;

    // Удалить пира по SenderID (например, по UDP-событию BYE).
    auto remove(const std::string& id) -> bool;

    // Найти пира по SenderID (нужно, чтобы по SEND_ID отправить сообщение).
    auto find(const std::string& id) const -> std::optional<Peer>;

    // Снимок таблицы для вывода в консоль (/list).
    auto snapshot() const -> std::vector<Peer>;

    auto size() const -> std::size_t;

    // TODO: периодически удалять пиров, от которых не было heartbeat дольше maxAge.
    auto removeStale(std::chrono::seconds maxAge = std::chrono::seconds(10)) -> std::size_t;

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Peer> peers_;
};
