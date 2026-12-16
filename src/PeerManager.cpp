#include "../include/PeerManager.hpp"

#include <mutex>

auto PeerManager::addOrUpdate(const Peer& peer) -> void {
    std::lock_guard<std::mutex> lock(mutex_);
    Peer& entry = peers_[peer.id];
    entry = peer;
    entry.lastSeen = std::chrono::steady_clock::now();
}

[[nodiscard]]
auto PeerManager::remove(const std::string& id) -> bool {
    std::lock_guard<std::mutex> lock(mutex_);
    return peers_.erase(id) > 0;
}

[[nodiscard]]
auto PeerManager::find(const std::string& id) const -> std::optional<Peer> {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = peers_.find(id);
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
    for (const auto& [id, peer] : peers_) {
        result.push_back(peer);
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
    // TODO: пройтись по peers_, удалить записи с lastSeen старше maxAge,
    // вернуть количество удалённых.
    std::lock_guard<std::mutex> lock(mutex_);
    const auto now = std::chrono::steady_clock::now();
    std::size_t removed = 0;
    for (auto it = peers_.begin(); it != peers_.end();) {
        if (now - it->second.lastSeen > maxAge) {
            it = peers_.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }
    return removed;
}
