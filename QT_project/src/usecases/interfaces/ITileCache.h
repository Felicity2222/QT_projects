#pragma once

#include "core/TileId.h"
#include "core/TileData.h"
#include <optional>
#include <cstddef>

namespace UseCases {

/**
 * @brief Abstract interface for an in-memory tile cache.
 * 
 * Implementations enforce an eviction policy (such as LRU).
 * 
 * Thread Safety: Implementations must be thread-safe for concurrent read and write operations.
 */
class ITileCache {
public:
    virtual ~ITileCache() = default;

    /**
     * @brief Retrieves a tile from cache if present. Updates LRU access recency.
     * Thread Safety: Thread-safe.
     */
    virtual std::optional<Core::TileData> get(const Core::TileId& id) = 0;

    /**
     * @brief Inserts or updates a tile in the cache, evicting the oldest if capacity is exceeded.
     * Thread Safety: Thread-safe.
     */
    virtual void put(const Core::TileId& id, Core::TileData data) = 0;

    /**
     * @brief Checks if a tile is currently resident in cache without updating recency.
     * Thread Safety: Thread-safe.
     */
    virtual bool contains(const Core::TileId& id) const = 0;

    /**
     * @brief Clears all entries from the cache.
     * Thread Safety: Thread-safe.
     */
    virtual void clear() = 0;

    /**
     * @brief Returns current number of items stored in cache.
     * Thread Safety: Thread-safe.
     */
    virtual size_t size() const = 0;

    /**
     * @brief Returns maximum capacity of the cache.
     * Thread Safety: Thread-safe.
     */
    virtual size_t capacity() const = 0;
};

} // namespace UseCases
