#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>
#include <mutex>
#include <memory>

namespace UseCases {

/**
 * @brief High-performance thread-safe memory buffer pool for tile RGBA buffers.
 * 
 * Pre-allocates and recycles 256 KB pixel buffers (256x256x4 bytes) to eliminate
 * continuous heap allocations (malloc/free) in worker threads, preventing memory fragmentation.
 * 
 * Thread Safety: Fully thread-safe via internal mutex.
 */
class MemoryBufferPool {
public:
    static constexpr size_t TILE_BUFFER_SIZE = 256 * 256 * 4; // 256 KB
    static constexpr size_t DEFAULT_MAX_POOL_SIZE = 64;

    explicit MemoryBufferPool(
        size_t initialCapacity = 16, 
        size_t maxPoolSize = DEFAULT_MAX_POOL_SIZE);

    ~MemoryBufferPool() = default;

    /**
     * @brief Acquires a reusable 256 KB buffer from the pool (or allocates new if pool is empty).
     * Thread Safety: Thread-safe.
     */
    std::vector<uint8_t> acquire();

    /**
     * @brief Returns a buffer back to the pool for reuse by other worker tasks.
     * If the pool is at maximum capacity, the buffer is naturally deallocated.
     * Thread Safety: Thread-safe.
     */
    void release(std::vector<uint8_t> buffer);

    /**
     * @brief Returns current count of idle buffers ready for immediate acquisition.
     */
    size_t availableCount() const;

    /**
     * @brief Returns maximum configured pool capacity.
     */
    size_t maxCapacity() const noexcept { return m_maxPoolSize; }

    /**
     * @brief Empties all idle buffers from the pool.
     */
    void clear();

private:
    size_t m_maxPoolSize;
    mutable std::mutex m_mutex;
    std::vector<std::vector<uint8_t>> m_idleBuffers;
};

} // namespace UseCases
