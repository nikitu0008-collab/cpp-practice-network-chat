#pragma once

#include "Common.hpp"

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class PeerManager {
public:
    PeerManager() = default;

    PeerManager(const PeerManager&) = delete;
    auto operator=(const PeerManager&) -> PeerManager& = delete;

    auto addOrUpdate(const Peer& peer) -> void;
    auto remove(const std::string& id) -> bool;
    auto find(const std::string& id) const -> std::optional<Peer>;
    auto snapshot() const -> std::vector<Peer>;
    auto size() const -> std::size_t;
    auto removeStale(std::chrono::seconds maxAge = std::chrono::seconds(10)) -> std::size_t;

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Peer> peers_;
};
