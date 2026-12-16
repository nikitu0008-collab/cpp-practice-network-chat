#include "../include/PeerManager.hpp"

#include <mutex>

auto PeerManager::addOrUpdate(const Peer& peer) -> void {
    mutex_.lock();
    std::unordered_map<std::string, Peer>::iterator it = peers_.find(peer.id);
    if (it != peers_.end()) {
        Peer& entry = it->second;
        entry = peer;
        entry.lastSeen = std::chrono::steady_clock::now();
        mutex_.unlock();
        return;
    }

    Peer entry = peer;
    entry.lastSeen = std::chrono::steady_clock::now();
    peers_.emplace(peer.id, entry);
    mutex_.unlock();
}

[[nodiscard]]
auto PeerManager::remove(const std::string& id) -> bool {
    mutex_.lock();
    const std::size_t erased = peers_.erase(id);
    mutex_.unlock();
    return erased > 0;
}

[[nodiscard]]
auto PeerManager::find(const std::string& id) const -> std::optional<Peer> {
    mutex_.lock();
    const std::unordered_map<std::string, Peer>::const_iterator it = peers_.find(id);
    if (it == peers_.end()) {
        mutex_.unlock();
        return std::nullopt;
    }
    const Peer found = peers_.at(id);
    mutex_.unlock();
    return found;
}

[[nodiscard]]
auto PeerManager::snapshot() const -> std::vector<Peer> {
    mutex_.lock();
    std::vector<Peer> result;
    result.reserve(peers_.size());
    for (std::unordered_map<std::string, Peer>::const_iterator it = peers_.begin(); it != peers_.end(); ++it) {
        result.push_back(it->second);
    }
    mutex_.unlock();
    return result;
}

[[nodiscard]]
auto PeerManager::size() const -> std::size_t {
    mutex_.lock();
    const std::size_t count = peers_.size();
    mutex_.unlock();
    return count;
}

[[nodiscard]]
auto PeerManager::removeStale(std::chrono::seconds maxAge) -> std::size_t {
    if (!mutex_.try_lock()) {
        return 0;
    }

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

    mutex_.unlock();
    return removed;
}
