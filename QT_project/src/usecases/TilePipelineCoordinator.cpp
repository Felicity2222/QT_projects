#include "TilePipelineCoordinator.h"
#include <utility>

namespace UseCases {

TilePipelineCoordinator::TilePipelineCoordinator(
    std::shared_ptr<ITileSource> source,
    std::shared_ptr<ITileCache> cache,
    std::shared_ptr<ITaskRunner> taskRunner,
    std::shared_ptr<InFlightTracker> inFlightTracker)
    : m_source(std::move(source))
    , m_cache(std::move(cache))
    , m_taskRunner(std::move(taskRunner))
    , m_inFlightTracker(std::move(inFlightTracker)) {
}

std::optional<Core::TileData> TilePipelineCoordinator::getFromCache(const Core::TileId& id) {
    if (m_cache) {
        return m_cache->get(id);
    }
    return std::nullopt;
}

void TilePipelineCoordinator::requestTile(
    const Core::TileId& id,
    int priority,
    std::shared_ptr<ICancellationToken> token,
    TileLoadedCallback callback) {

    // 1. Check in-memory cache
    if (m_cache) {
        auto cached = m_cache->get(id);
        if (cached.has_value()) {
            if (callback) {
                callback(id, *cached);
            }
            return;
        }
    }

    // 2. Early cancellation check
    if (token && token->isCancelled()) {
        return;
    }

    // 3. Deduplication check: only one task per TileId
    if (m_inFlightTracker && !m_inFlightTracker->tryAcquire(id)) {
        return;
    }

    // 4. Dispatch to background executor
    if (!m_taskRunner) {
        if (m_inFlightTracker) {
            m_inFlightTracker->release(id);
        }
        return;
    }

    auto source = m_source;
    auto cache = m_cache;
    auto tracker = m_inFlightTracker;

    m_taskRunner->postTask([id, token, callback, source, cache, tracker]() {
        // Guard to ensure tracker is released on exit
        struct CleanupGuard {
            std::shared_ptr<InFlightTracker> trk;
            Core::TileId tile;
            ~CleanupGuard() {
                if (trk) {
                    trk->release(tile);
                }
            }
        } guard{tracker, id};

        if (token && token->isCancelled()) {
            return;
        }

        if (!source) {
            return;
        }

        // Dummy token if null provided
        class NoopToken : public ICancellationToken {
        public:
            bool isCancelled() const noexcept override { return false; }
            void cancel() noexcept override {}
        } dummyToken;

        const ICancellationToken& actualToken = token ? *token : dummyToken;
        auto tileData = source->fetchTile(id, actualToken);

        if (token && token->isCancelled()) {
            return;
        }

        if (tileData.has_value() && tileData->isValid()) {
            if (cache) {
                cache->put(id, *tileData);
            }
            if (callback) {
                callback(id, *tileData);
            }
        }
    }, priority);
}

void TilePipelineCoordinator::cancelAll() {
    if (m_taskRunner) {
        m_taskRunner->cancelAllPending();
    }
    if (m_inFlightTracker) {
        m_inFlightTracker->clear();
    }
}

} // namespace UseCases
