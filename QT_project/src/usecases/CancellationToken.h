#pragma once

#include "interfaces/ICancellationToken.h"
#include <atomic>

namespace UseCases {

/**
 * @brief Thread-safe atomic implementation of ICancellationToken.
 * 
 * Uses std::atomic<bool> to provide lock-free cancellation queries.
 * 
 * Thread Safety: Fully thread-safe. Can be cancelled from one thread (e.g. GUI)
 * and read from multiple worker threads without data races.
 */
class CancellationToken : public ICancellationToken {
public:
    explicit CancellationToken(bool initialCancelled = false) noexcept
        : m_cancelled(initialCancelled) {}

    bool isCancelled() const noexcept override {
        return m_cancelled.load(std::memory_order_relaxed);
    }

    void cancel() noexcept override {
        m_cancelled.store(true, std::memory_order_relaxed);
    }

    void reset() noexcept {
        m_cancelled.store(false, std::memory_order_relaxed);
    }

private:
    std::atomic<bool> m_cancelled{false};
};

} // namespace UseCases
