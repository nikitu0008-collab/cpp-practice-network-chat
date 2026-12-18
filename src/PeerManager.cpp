#include "../include/PeerManager.hpp"

#include <mutex>

auto PeerManager::addOrUpdate(const Peer &peer) -> void {
    std::lock_guard<std::mutex> lock(mutex_);
    std::unordered_map<std::string, Peer>::iterator it = peers_.find(peer.id);
    if (it != peers_.end()) {
        it->second = peer;
        it->second.last_seen = std::chrono::steady_clock::now();
        return;
    }

    Peer entry = peer;
    entry.last_seen = std::chrono::steady_clock::now();
    peers_.emplace(peer.id, entry);
}

auto PeerManager::remove(const std::string &id) -> bool {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::size_t erased = peers_.erase(id);
    return erased > 0;
}

auto PeerManager::find(const std::string &id) const -> std::optional<Peer> {
    std::lock_guard<std::mutex> lock(mutex_);
    std::unordered_map<std::string, Peer>::const_iterator it = peers_.find(id);
    if (it == peers_.end()) {
        return std::nullopt;
    }
    return it->second;
}

auto PeerManager::snapshot() const -> std::vector<Peer> {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Peer> result;
    result.reserve(peers_.size());
    for (std::unordered_map<std::string, Peer>::const_iterator it = peers_.begin();
         it != peers_.end(); it++) {
        result.push_back(it->second);
    }
    return result;
}

auto PeerManager::size() const -> std::size_t {
    std::lock_guard<std::mutex> lock(mutex_);
    return peers_.size();
}

auto PeerManager::removeStale(std::chrono::seconds max_age) -> std::size_t {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::size_t removed = 0;
    for (std::unordered_map<std::string, Peer>::iterator it = peers_.begin(); it != peers_.end();) {
        if (now - it->second.last_seen > max_age) {
            it = peers_.erase(it);
            removed++;
        } else {
            it++;
        }
    }
    return removed;
}
