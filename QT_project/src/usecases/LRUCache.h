#pragma once

#include "interfaces/ITileCache.h"
#include <list>
#include <unordered_map>
#include <mutex>

namespace UseCases {

/**
 * @brief Thread-safe Least Recently Used (LRU) memory cache implementing ITileCache.
 * 
 * Uses std::list for O(1) recency reordering and std::unordered_map for O(1) key lookups.
 * Internal synchronization uses std::mutex to guarantee thread safety.
 * 
 * Thread Safety: Fully thread-safe. Multiple threads can safely invoke get/put/contains concurrently.
 */
class LRUCache : public ITileCache {
public:
    explicit LRUCache(size_t capacity = 512)
        : m_capacity(capacity > 0 ? capacity : 1) {}

    ~LRUCache() override = default;

    std::optional<Core::TileData> get(const Core::TileId& id) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_lookup.find(id);
        if (it == m_lookup.end()) {
            return std::nullopt;
        }

        // Move accessed node to front of the list (Most Recently Used)
        m_items.splice(m_items.begin(), m_items, it->second);
        return it->second->second;
    }

    void put(const Core::TileId& id, Core::TileData data) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_lookup.find(id);
        if (it != m_lookup.end()) {
            // Update existing element and move to front
            it->second->second = std::move(data);
            m_items.splice(m_items.begin(), m_items, it->second);
            return;
        }

        // Check if eviction is necessary
        if (m_items.size() >= m_capacity) {
            auto oldest = m_items.back();
            m_lookup.erase(oldest.first);
            m_items.pop_back();
        }

        // Insert new entry at the front
        m_items.emplace_front(id, std::move(data));
        m_lookup[id] = m_items.begin();
    }

    bool contains(const Core::TileId& id) const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_lookup.find(id) != m_lookup.end();
    }

    void clear() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_lookup.clear();
        m_items.clear();
    }

    size_t size() const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_items.size();
    }

    size_t capacity() const override {
        return m_capacity;
    }

    void setCapacity(size_t newCapacity) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_capacity = (newCapacity > 0) ? newCapacity : 1;
        while (m_items.size() > m_capacity) {
            auto oldest = m_items.back();
            m_lookup.erase(oldest.first);
            m_items.pop_back();
        }
    }

private:
    using ItemList = std::list<std::pair<Core::TileId, Core::TileData>>;

    size_t m_capacity;
    mutable std::mutex m_mutex;
    ItemList m_items;
    std::unordered_map<Core::TileId, ItemList::iterator> m_lookup;
};

} // namespace UseCases
