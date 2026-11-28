#pragma once

#include "core/TileId.h"
#include <unordered_set>
#include <mutex>

namespace UseCases {

/**
 * @brief Thread-safe tracker to prevent duplicate in-flight requests for the same tile.
 * 
 * If a tile is already queued or being computed in a background worker, subsequent
 * requests for the same tile are suppressed.
 * 
 * Thread Safety: Fully thread-safe via internal mutex synchronization.
 */
class InFlightTracker {
public:
    InFlightTracker() = default;

    /**
     * @brief Atomically attempts to acquire execution rights for the given TileId.
     * @return true if successfully acquired (was not in-flight), false if already in-flight.
     * Thread Safety: Thread-safe.
     */
    bool tryAcquire(const Core::TileId& id) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_inFlight.find(id) != m_inFlight.end()) {
            return false;
        }
        m_inFlight.insert(id);
        return true;
    }

    /**
     * @brief Releases execution rights for the given TileId upon completion or cancellation.
     * Thread Safety: Thread-safe.
     */
    void release(const Core::TileId& id) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_inFlight.erase(id);
    }

    /**
     * @brief Checks if a tile is currently in-flight.
     * Thread Safety: Thread-safe.
     */
    bool isInFlight(const Core::TileId& id) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_inFlight.find(id) != m_inFlight.end();
    }

    /**
     * @brief Returns the total number of currently active in-flight requests.
     * Thread Safety: Thread-safe.
     */
    size_t count() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_inFlight.size();
    }

    /**
     * @brief Clears all in-flight entries.
     * Thread Safety: Thread-safe.
     */
    void clear() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_inFlight.clear();
    }

private:
    mutable std::mutex m_mutex;
    std::unordered_set<Core::TileId> m_inFlight;
};

} // namespace UseCases
