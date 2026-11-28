#include "MemoryBufferPool.h"
#include <algorithm>

namespace UseCases {

MemoryBufferPool::MemoryBufferPool(size_t initialCapacity, size_t maxPoolSize)
    : m_maxPoolSize(std::max(size_t(1), maxPoolSize)) {
    
    size_t preloadCount = std::min(initialCapacity, m_maxPoolSize);
    m_idleBuffers.reserve(m_maxPoolSize);

    for (size_t i = 0; i < preloadCount; ++i) {
        m_idleBuffers.emplace_back(TILE_BUFFER_SIZE, 0);
    }
}

std::vector<uint8_t> MemoryBufferPool::acquire() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_idleBuffers.empty()) {
        auto buffer = std::move(m_idleBuffers.back());
        m_idleBuffers.pop_back();
        if (buffer.size() != TILE_BUFFER_SIZE) {
            buffer.resize(TILE_BUFFER_SIZE);
        }
        return buffer;
    }
    // Allocate new buffer if idle pool is empty
    return std::vector<uint8_t>(TILE_BUFFER_SIZE, 0);
}

void MemoryBufferPool::release(std::vector<uint8_t> buffer) {
    if (buffer.size() != TILE_BUFFER_SIZE) {
        return; // Reject malformed buffers
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_idleBuffers.size() < m_maxPoolSize) {
        m_idleBuffers.push_back(std::move(buffer));
    }
    // Otherwise buffer is allowed to destruct and return memory to OS
}

size_t MemoryBufferPool::availableCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_idleBuffers.size();
}

void MemoryBufferPool::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_idleBuffers.clear();
}

} // namespace UseCases
