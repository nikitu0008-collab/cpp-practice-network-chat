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

    auto addOrUpdate(const Peer &peer) -> void;
    [[nodiscard]]
    auto remove(const std::string &id) -> bool;
    [[nodiscard]]
    auto find(const std::string &id) const -> std::optional<Peer>;
    [[nodiscard]]
    auto snapshot() const -> std::vector<Peer>;
    [[nodiscard]]
    auto size() const -> std::size_t;
    [[nodiscard]]
    auto removeStale(std::chrono::seconds max_age = std::chrono::seconds(10)) -> std::size_t;

  private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Peer> peers_;
};
