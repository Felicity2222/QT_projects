#pragma once

#include <QObject>
#include <QTest>
#include "usecases/MemoryBufferPool.h"
#include <thread>
#include <vector>

class TestMemoryBufferPool : public QObject {
    Q_OBJECT

private slots:
    void testAcquireAndRelease() {
        UseCases::MemoryBufferPool pool(4, 8);
        QCOMPARE(pool.availableCount(), static_cast<size_t>(4));

        auto buf1 = pool.acquire();
        QCOMPARE(buf1.size(), UseCases::MemoryBufferPool::TILE_BUFFER_SIZE);
        QCOMPARE(pool.availableCount(), static_cast<size_t>(3));

        auto buf2 = pool.acquire();
        QCOMPARE(pool.availableCount(), static_cast<size_t>(2));

        pool.release(std::move(buf1));
        QCOMPARE(pool.availableCount(), static_cast<size_t>(3));

        pool.release(std::move(buf2));
        QCOMPARE(pool.availableCount(), static_cast<size_t>(4));
    }

    void testCapacityCap() {
        // Pool with max 2 buffers
        UseCases::MemoryBufferPool pool(1, 2);
        QCOMPARE(pool.availableCount(), static_cast<size_t>(1));

        std::vector<uint8_t> extra1(UseCases::MemoryBufferPool::TILE_BUFFER_SIZE, 1);
        std::vector<uint8_t> extra2(UseCases::MemoryBufferPool::TILE_BUFFER_SIZE, 2);
        std::vector<uint8_t> extra3(UseCases::MemoryBufferPool::TILE_BUFFER_SIZE, 3);

        pool.release(std::move(extra1));
        QCOMPARE(pool.availableCount(), static_cast<size_t>(2)); // Now at max!

        pool.release(std::move(extra2)); // Should be discarded
        QCOMPARE(pool.availableCount(), static_cast<size_t>(2));

        pool.release(std::move(extra3)); // Should be discarded
        QCOMPARE(pool.availableCount(), static_cast<size_t>(2));
    }

    void testConcurrentPoolAccess() {
        UseCases::MemoryBufferPool pool(8, 32);
        constexpr int threadCount = 4;
        constexpr int iterations = 100;
        std::vector<std::thread> workers;
        workers.reserve(threadCount);

        for (int t = 0; t < threadCount; ++t) {
            workers.emplace_back([&pool, iterations]() {
                for (int i = 0; i < iterations; ++i) {
                    auto buf = pool.acquire();
                    Q_ASSERT(buf.size() == UseCases::MemoryBufferPool::TILE_BUFFER_SIZE);
                    buf[0] = 42; // Touch memory
                    pool.release(std::move(buf));
                }
            });
        }

        for (auto& w : workers) {
            w.join();
        }

        QVERIFY(pool.availableCount() <= pool.maxCapacity());
    }
};
