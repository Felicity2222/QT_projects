#pragma once

#include <functional>

namespace UseCases {

/**
 * @brief Abstract interface for scheduling and executing asynchronous tasks.
 * 
 * Completely decouples the Use Cases from specific threading frameworks (QThreadPool,
 * std::thread, or custom thread pools).
 * 
 * In production, a Qt-based runner (QtTaskRunner) is used.
 * In unit tests, a synchronous runner (SyncTaskRunner) can be injected for deterministic testing.
 * 
 * Thread Safety: Implementations must allow posting tasks safely from any thread.
 */
class ITaskRunner {
public:
    virtual ~ITaskRunner() = default;

    /**
     * @brief Posts an asynchronous task for background execution.
     * 
     * @param task Callable unit of work to execute.
     * @param priority Execution priority (higher value = earlier execution in queue).
     * 
     * Thread Safety: Thread-safe, non-blocking.
     */
    virtual void postTask(std::function<void()> task, int priority = 0) = 0;

    /**
     * @brief Clears pending tasks that have not yet started execution.
     * 
     * Thread Safety: Thread-safe.
     */
    virtual void cancelAllPending() = 0;
};

} // namespace UseCases
