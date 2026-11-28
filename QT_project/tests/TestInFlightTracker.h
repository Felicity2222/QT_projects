#pragma once

#include <QObject>
#include <QTest>
#include "usecases/InFlightTracker.h"
#include <thread>
#include <atomic>
#include <vector>

class TestInFlightTracker : public QObject {
    Q_OBJECT

private slots:
    void testBasicDeduplication() {
        UseCases::InFlightTracker tracker;
        Core::TileId tile(3, 4, 5);

        QVERIFY(!tracker.isInFlight(tile));
        QCOMPARE(tracker.count(), static_cast<size_t>(0));


        QVERIFY(tracker.tryAcquire(tile));
        QVERIFY(tracker.isInFlight(tile));
        QCOMPARE(tracker.count(), static_cast<size_t>(1));


        QVERIFY(!tracker.tryAcquire(tile));
        QCOMPARE(tracker.count(), static_cast<size_t>(1));


        tracker.release(tile);
        QVERIFY(!tracker.isInFlight(tile));
        QCOMPARE(tracker.count(), static_cast<size_t>(0));

        QVERIFY(tracker.tryAcquire(tile));
    }

    void testConcurrentRaceForSameTile() {
        UseCases::InFlightTracker tracker;
        Core::TileId contendedTile(5, 10, 10);

        constexpr int numThreads = 8;
        std::atomic<int> successCount{0};
        std::vector<std::thread> threads;
        threads.reserve(numThreads);

        for (int i = 0; i < numThreads; ++i) {
            threads.emplace_back([&tracker, contendedTile, &successCount]() {
                if (tracker.tryAcquire(contendedTile)) {
                    successCount.fetch_add(1, std::memory_order_relaxed);
                }
            });
        }

        for (auto& t : threads) {
            t.join();
        }


        QCOMPARE(successCount.load(), 1);
        QCOMPARE(tracker.count(), static_cast<size_t>(1));
    }
};
