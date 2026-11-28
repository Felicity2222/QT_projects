#pragma once

namespace UseCases {

/**
 * @brief Interface for cooperative task cancellation.
 * 
 * Allows long-running or queued tasks to poll whether cancellation was requested
 * by the caller (for example, when the user zooms past zoom levels quickly).
 * 
 * Thread Safety: Implementations must be thread-safe (methods callable from any thread).
 */
class ICancellationToken {
public:
    virtual ~ICancellationToken() = default;

    /**
     * @brief Checks if task cancellation has been requested.
     * @return true if cancelled, false otherwise.
     * Thread Safety: Thread-safe, non-blocking.
     */
    virtual bool isCancelled() const noexcept = 0;

    /**
     * @brief Signals cancellation request to the task.
     * Thread Safety: Thread-safe.
     */
    virtual void cancel() noexcept = 0;
};

} // namespace UseCases
