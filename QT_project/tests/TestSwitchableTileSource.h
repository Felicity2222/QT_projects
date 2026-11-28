#pragma once

#include <QObject>
#include <QTest>
#include "adapters/SwitchableTileSource.h"
#include <atomic>
#include <thread>
#include <vector>

namespace {

class DummyCounterSource : public UseCases::ITileSource {
public:
    int idValue = 0;
    std::atomic<int> calls{0};

    explicit DummyCounterSource(int val) : idValue(val) {}

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& /*id*/, 
        const UseCases::ICancellationToken& /*token*/) override {
        calls.fetch_add(1, std::memory_order_relaxed);
        std::vector<uint8_t> pixels(256 * 256 * 4, static_cast<uint8_t>(idValue));
        return Core::TileData(256, 256, std::move(pixels));
    }
};

} // namespace

class TestSwitchableTileSource : public QObject {
    Q_OBJECT

private slots:
    void testDynamicSwitching() {
        Adapters::SwitchableTileSource switchable;

        auto src1 = std::make_shared<DummyCounterSource>(101);
        auto src2 = std::make_shared<DummyCounterSource>(202);

        switchable.registerSource(Adapters::SwitchableTileSource::SourceMode::Procedural, src1);
        switchable.registerSource(Adapters::SwitchableTileSource::SourceMode::OpenStreetMap, src2);

        Core::TileId tile(1, 0, 0);
        class DummyToken : public UseCases::ICancellationToken {
        public:
            bool isCancelled() const noexcept override { return false; }
            void cancel() noexcept override {}
        } token;

        // Active mode: Procedural (src1)
        switchable.setMode(Adapters::SwitchableTileSource::SourceMode::Procedural);
        auto res1 = switchable.fetchTile(tile, token);
        QVERIFY(res1.has_value());
        QCOMPARE(src1->calls.load(), 1);
        QCOMPARE(src2->calls.load(), 0);
        QCOMPARE(res1->pixels()[0], static_cast<uint8_t>(101));

        // Switch to OpenStreetMap (src2) on the fly!
        switchable.setMode(Adapters::SwitchableTileSource::SourceMode::OpenStreetMap);
        auto res2 = switchable.fetchTile(tile, token);
        QVERIFY(res2.has_value());
        QCOMPARE(src1->calls.load(), 1); // Not called
        QCOMPARE(src2->calls.load(), 1); // Called!
        QCOMPARE(res2->pixels()[0], static_cast<uint8_t>(202));
    }

    void testConcurrentFetchDuringSwitch() {
        Adapters::SwitchableTileSource switchable;
        auto srcA = std::make_shared<DummyCounterSource>(1);
        auto srcB = std::make_shared<DummyCounterSource>(2);

        switchable.registerSource(Adapters::SwitchableTileSource::SourceMode::Procedural, srcA);
        switchable.registerSource(Adapters::SwitchableTileSource::SourceMode::OpenStreetMap, srcB);

        constexpr int threadCount = 4;
        constexpr int iterations = 100;
        std::vector<std::thread> threads;
        threads.reserve(threadCount);

        for (int i = 0; i < threadCount; ++i) {
            threads.emplace_back([&switchable, iterations, i]() {
                class DummyToken : public UseCases::ICancellationToken {
                public:
                    bool isCancelled() const noexcept override { return false; }
                    void cancel() noexcept override {}
                } token;
                for (int j = 0; j < iterations; ++j) {
                    if (j % 10 == 0) {
                        switchable.setMode((j % 20 == 0) 
                            ? Adapters::SwitchableTileSource::SourceMode::Procedural 
                            : Adapters::SwitchableTileSource::SourceMode::OpenStreetMap);
                    }
                    auto res = switchable.fetchTile(Core::TileId(1, i, j % 2), token);
                    Q_UNUSED(res);
                }
            });
        }

        for (auto& t : threads) {
            t.join();
        }

        QVERIFY(srcA->calls.load() + srcB->calls.load() == threadCount * iterations);
    }
};
