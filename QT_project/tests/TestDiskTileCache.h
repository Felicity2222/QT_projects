#pragma once

#include <QObject>
#include <QTest>
#include <QDir>
#include "adapters/DiskTileCache.h"
#include "adapters/CachedTileSource.h"

namespace {

class CountingMockSource : public UseCases::ITileSource {
public:
    std::atomic<int> fetchCount{0};

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& /*id*/, 
        const UseCases::ICancellationToken& /*token*/) override {
        fetchCount.fetch_add(1, std::memory_order_relaxed);
        std::vector<uint8_t> pixels(256 * 256 * 4, 77);
        return Core::TileData(256, 256, std::move(pixels));
    }
};

} // namespace

class TestDiskTileCache : public QObject {
    Q_OBJECT

private:
    QString m_testDir;

    Core::TileData makeTestTile(uint8_t fillVal) {
        std::vector<uint8_t> pixels(256 * 256 * 4, fillVal);
        return Core::TileData(256, 256, std::move(pixels));
    }

private slots:
    void initTestCase() {
        m_testDir = QDir::tempPath() + "/TileMapApp_UnitTest_DiskCache";
        QDir(m_testDir).removeRecursively();
    }

    void cleanupTestCase() {
        QDir(m_testDir).removeRecursively();
    }

    void testDiskPutAndGet() {
        Adapters::DiskTileCache cache(m_testDir.toStdString(), 50 * 1024 * 1024);
        Core::TileId tile(2, 3, 3);
        const std::string sourceId = "test_src";

        QVERIFY(!cache.contains(sourceId, tile));
        QVERIFY(!cache.get(sourceId, tile).has_value());

        // Put tile
        cache.put(sourceId, tile, makeTestTile(123));
        QVERIFY(cache.contains(sourceId, tile));
        QVERIFY(cache.currentDiskUsageBytes() > 0);

        // Get tile back
        auto retrieved = cache.get(sourceId, tile);
        QVERIFY(retrieved.has_value());
        QCOMPARE(retrieved->width(), 256);
        QCOMPARE(retrieved->height(), 256);
        QVERIFY(retrieved->isValid());
    }

    void testCachedTileSourceDecoratorHit() {
        auto diskCache = std::make_shared<Adapters::DiskTileCache>(m_testDir.toStdString());
        auto innerSource = std::make_shared<CountingMockSource>();
        Adapters::CachedTileSource cachedSource("osm_test", innerSource, diskCache);

        Core::TileId tile(4, 5, 6);
        class NoopToken : public UseCases::ICancellationToken {
        public:
            bool isCancelled() const noexcept override { return false; }
            void cancel() noexcept override {}
        } token;

        // 1st request -> disk miss -> queries innerSource
        auto res1 = cachedSource.fetchTile(tile, token);
        QVERIFY(res1.has_value());
        QCOMPARE(innerSource->fetchCount.load(), 1);
        QVERIFY(diskCache->contains("osm_test", tile));

        // 2nd request -> disk hit -> should NOT call innerSource!
        auto res2 = cachedSource.fetchTile(tile, token);
        QVERIFY(res2.has_value());
        QCOMPARE(innerSource->fetchCount.load(), 1); // Still 1!
    }

    void testDiskClear() {
        Adapters::DiskTileCache cache(m_testDir.toStdString());
        cache.put("src", Core::TileId(1, 0, 0), makeTestTile(99));
        QVERIFY(cache.currentDiskUsageBytes() > 0);

        cache.clear();
        QCOMPARE(cache.currentDiskUsageBytes(), static_cast<uint64_t>(0));
        QVERIFY(!cache.contains("src", Core::TileId(1, 0, 0)));
    }
};
