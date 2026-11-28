#pragma once

#include "interfaces/ITileSource.h"
#include "interfaces/ITileCache.h"
#include "interfaces/ITaskRunner.h"
#include "interfaces/ICancellationToken.h"
#include "InFlightTracker.h"
#include <memory>
#include <functional>

namespace UseCases {

/**
 * @brief Coordinates the lifecycle of tile retrieval across cache, in-flight tracking,
 * and asynchronous task execution.
 * 
 * Flow:
 * 1. Checks in-memory cache (ITileCache). If hit, notifies immediately.
 * 2. Checks InFlightTracker to prevent redundant duplicate requests.
 * 3. Enqueues an asynchronous task in ITaskRunner.
 * 4. Checks ICancellationToken before and during fetchTile() to abort stale requests.
 * 5. On success, writes to cache and delivers result via callback.
 * 
 * Thread Safety: Thread-safe coordinator. Methods can be invoked concurrently.
 */
class TilePipelineCoordinator {
public:
    using TileLoadedCallback = std::function<void(const Core::TileId&, const Core::TileData&)>;

    TilePipelineCoordinator(
        std::shared_ptr<ITileSource> source,
        std::shared_ptr<ITileCache> cache,
        std::shared_ptr<ITaskRunner> taskRunner,
        std::shared_ptr<InFlightTracker> inFlightTracker);

    ~TilePipelineCoordinator() = default;

    /**
     * @brief Requests retrieval of a tile, either from cache or asynchronously.
     * 
     * @param id The tile coordinate.
     * @param priority Task priority (higher loads earlier).
     * @param token Cancellation token.
     * @param callback Function called upon tile availability.
     */
    void requestTile(
        const Core::TileId& id,
        int priority,
        std::shared_ptr<ICancellationToken> token,
        TileLoadedCallback callback);

    /**
     * @brief Direct synchronous query into the tile cache.
     */
    std::optional<Core::TileData> getFromCache(const Core::TileId& id);

    /**
     * @brief Clears pending tasks from the task runner and clears in-flight tracking.
     */
    void cancelAll();

    std::shared_ptr<ITileCache> cache() const noexcept { return m_cache; }
    std::shared_ptr<InFlightTracker> inFlightTracker() const noexcept { return m_inFlightTracker; }

private:
    std::shared_ptr<ITileSource> m_source;
    std::shared_ptr<ITileCache> m_cache;
    std::shared_ptr<ITaskRunner> m_taskRunner;
    std::shared_ptr<InFlightTracker> m_inFlightTracker;
};

} // namespace UseCases
