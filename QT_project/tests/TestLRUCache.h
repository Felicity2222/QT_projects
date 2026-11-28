#pragma once

#include <QObject>
#include <QTest>
#include "usecases/LRUCache.h"
#include <thread>
#include <vector>

class TestLRUCache : public QObject {
    Q_OBJECT

private:
    Core::TileData makeDummyTile(uint8_t fillVal) {
        std::vector<uint8_t> pixels(256 * 256 * 4, fillVal);
        return Core::TileData(256, 256, std::move(pixels));
    }

private slots:
    void testBasicPutAndGet() {
        UseCases::LRUCache cache(10);
        Core::TileId id(1, 0, 0);

        QVERIFY(!cache.contains(id));
        QVERIFY(!cache.get(id).has_value());

        cache.put(id, makeDummyTile(42));
        QVERIFY(cache.contains(id));
        QCOMPARE(cache.size(), static_cast<size_t>(1));

        auto retrieved = cache.get(id);
        QVERIFY(retrieved.has_value());
        QCOMPARE(retrieved->pixels()[0], static_cast<uint8_t>(42));
    }

    void testLruEvictionPolicy() {
        // Cache with capacity of 3 items
        UseCases::LRUCache cache(3);

        Core::TileId t1(1, 1, 1);
        Core::TileId t2(1, 2, 2);
        Core::TileId t3(1, 3, 3);
        Core::TileId t4(1, 4, 4);

        cache.put(t1, makeDummyTile(1));
        cache.put(t2, makeDummyTile(2));
        cache.put(t3, makeDummyTile(3));
        QCOMPARE(cache.size(), static_cast<size_t>(3));

        // Touch t1, making t2 the least recently used
        auto res = cache.get(t1);
        QVERIFY(res.has_value());

        // Now put t4 -> t2 should be evicted!
        cache.put(t4, makeDummyTile(4));
        QCOMPARE(cache.size(), static_cast<size_t>(3));

        QVERIFY(cache.contains(t1)); // Touched, must remain
        QVERIFY(!cache.contains(t2)); // Oldest, must be evicted!
        QVERIFY(cache.contains(t3)); // Must remain
        QVERIFY(cache.contains(t4)); // Newly inserted
    }

    void testConcurrentAccess() {
        UseCases::LRUCache cache(50);
        constexpr int numThreads = 4;
        constexpr int operationsPerThread = 200;

        std::vector<std::thread> workers;
        workers.reserve(numThreads);

        for (int t = 0; t < numThreads; ++t) {
            workers.emplace_back([&cache, t, this]() {
                for (int i = 0; i < operationsPerThread; ++i) {
                    Core::TileId id(t, i % 20, 0);
                    if (i % 2 == 0) {
                        cache.put(id, makeDummyTile(static_cast<uint8_t>(i)));
                    } else {
                        cache.get(id);
                    }
                }
            });
        }

        for (auto& w : workers) {
            w.join();
        }

        QVERIFY(cache.size() <= cache.capacity());
    }
};
