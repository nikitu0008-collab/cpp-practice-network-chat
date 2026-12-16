#include "../include/PeerManager.hpp"

#include <mutex>

auto PeerManager::addOrUpdate(const Peer& peer) -> void {
    std::lock_guard<std::mutex> lock(mutex_);
    std::unordered_map<std::string, Peer>::iterator it = peers_.find(peer.id);
    if (it != peers_.end()) {
        it->second = peer;
        it->second.lastSeen = std::chrono::steady_clock::now();
        return;
    }

    Peer entry = peer;
    entry.lastSeen = std::chrono::steady_clock::now();
    peers_.emplace(peer.id, entry);
}

[[nodiscard]]
auto PeerManager::remove(const std::string& id) -> bool {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::size_t erased = peers_.erase(id);
    return erased > 0;
}

[[nodiscard]]
auto PeerManager::find(const std::string& id) const -> std::optional<Peer> {
    std::lock_guard<std::mutex> lock(mutex_);
    std::unordered_map<std::string, Peer>::const_iterator it = peers_.find(id);
    if (it == peers_.end()) {
        return std::nullopt;
    }
    return it->second;
}

[[nodiscard]]
auto PeerManager::snapshot() const -> std::vector<Peer> {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Peer> result;
    result.reserve(peers_.size());
    for (std::unordered_map<std::string, Peer>::const_iterator it = peers_.begin(); it != peers_.end(); ++it) {
        result.push_back(it->second);
    }
    return result;
}

[[nodiscard]]
auto PeerManager::size() const -> std::size_t {
    std::lock_guard<std::mutex> lock(mutex_);
    return peers_.size();
}

[[nodiscard]]
auto PeerManager::removeStale(std::chrono::seconds maxAge) -> std::size_t {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::size_t removed = 0;
    for (std::unordered_map<std::string, Peer>::iterator it = peers_.begin(); it != peers_.end();) {
        if (now - it->second.lastSeen > maxAge) {
            it = peers_.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }
    return removed;
}
