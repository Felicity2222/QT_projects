#pragma once

#include <QObject>
#include <QTest>
#include "usecases/TilePipelineCoordinator.h"
#include "usecases/LRUCache.h"
#include "usecases/InFlightTracker.h"
#include "usecases/CancellationToken.h"
#include <atomic>

namespace {

/**
 * @brief Synchronous task runner for deterministic unit testing without race conditions.
 */
class SyncTaskRunner : public UseCases::ITaskRunner {
public:
    void postTask(std::function<void()> task, int /*priority*/) override {
        if (task) {
            task();
        }
    }
    void cancelAllPending() override {}
};

/**
 * @brief Mock tile source to count invocation and simulate results.
 */
class MockTileSource : public UseCases::ITileSource {
public:
    std::atomic<int> fetchCallCount{0};

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& /*id*/, 
        const UseCases::ICancellationToken& token) override {
        
        if (token.isCancelled()) {
            return std::nullopt;
        }

        fetchCallCount.fetch_add(1, std::memory_order_relaxed);
        std::vector<uint8_t> pixels(256 * 256 * 4, 128);
        return Core::TileData(256, 256, std::move(pixels));
    }
};

} // namespace

class TestTilePipelineCoordinator : public QObject {
    Q_OBJECT

private slots:
    void testCacheHitAvoidsSourceFetch() {
        auto mockSource = std::make_shared<MockTileSource>();
        auto cache = std::make_shared<UseCases::LRUCache>(10);
        auto runner = std::make_shared<SyncTaskRunner>();
        auto tracker = std::make_shared<UseCases::InFlightTracker>();

        UseCases::TilePipelineCoordinator coordinator(mockSource, cache, runner, tracker);

        Core::TileId tile(2, 1, 1);
        int callbackCount = 0;

        // 1st request -> Cache miss -> fetch from mockSource
        coordinator.requestTile(tile, 0, nullptr, [&callbackCount](const Core::TileId&, const Core::TileData&) {
            ++callbackCount;
        });

        QCOMPARE(mockSource->fetchCallCount.load(), 1);
        QCOMPARE(callbackCount, 1);
        QCOMPARE(cache->size(), static_cast<size_t>(1));

        // 2nd request for same tile -> Cache hit -> should NOT call mockSource!
        coordinator.requestTile(tile, 0, nullptr, [&callbackCount](const Core::TileId&, const Core::TileData&) {
            ++callbackCount;
        });

        QCOMPARE(mockSource->fetchCallCount.load(), 1); // Still 1!
        QCOMPARE(callbackCount, 2);
    }

    void testCancellationAbortsExecution() {
        auto mockSource = std::make_shared<MockTileSource>();
        auto cache = std::make_shared<UseCases::LRUCache>(10);
        auto runner = std::make_shared<SyncTaskRunner>();
        auto tracker = std::make_shared<UseCases::InFlightTracker>();

        UseCases::TilePipelineCoordinator coordinator(mockSource, cache, runner, tracker);

        Core::TileId tile(4, 2, 3);
        auto token = std::make_shared<UseCases::CancellationToken>();
        token->cancel(); // Cancelled before dispatch

        bool callbackCalled = false;
        coordinator.requestTile(tile, 0, token, [&callbackCalled](const Core::TileId&, const Core::TileData&) {
            callbackCalled = true;
        });

        // Source must not have been fetched and callback must not have been invoked
        QCOMPARE(mockSource->fetchCallCount.load(), 0);
        QVERIFY(!callbackCalled);
        QVERIFY(!cache->contains(tile));
        QVERIFY(!tracker->isInFlight(tile));
    }
};
