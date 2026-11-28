#pragma once

#include <QObject>
#include <QTest>
#include "usecases/CalculateVisibleTilesUseCase.h"
#include "core/Viewport.h"

class TestCalculateVisibleTiles : public QObject {
    Q_OBJECT

private slots:
    void testCenterFirstOrdering() {
        UseCases::CalculateVisibleTilesUseCase useCase;

        // Viewport: zoom 3, world size = 2048x2048.
        // Center exactly in the middle of tile (3, 4, 4): 4.5 * 256 = 1152.0
        Core::Viewport vp(1152.0, 1152.0, 3, 512, 512);

        auto tiles = useCase.execute(vp);
        QVERIFY(!tiles.empty());

        // The first tile must be tile (3, 4, 4) which contains the center
        const auto& firstTile = tiles.front();
        QCOMPARE(firstTile.zoom, 3);
        QCOMPARE(firstTile.x, 4);
        QCOMPARE(firstTile.y, 4);

        // Verify ordering: distances from center must be monotonically non-decreasing
        double prevDistSq = 0.0;
        const double centerTileX = vp.centerX / 256.0;
        const double centerTileY = vp.centerY / 256.0;

        for (const auto& t : tiles) {
            double dx = (t.x + 0.5) - centerTileX;
            double dy = (t.y + 0.5) - centerTileY;
            double distSq = dx * dx + dy * dy;
            QVERIFY(distSq >= prevDistSq - 1e-6);
            prevDistSq = distSq;
        }
    }

    void testInvalidViewportReturnsEmpty() {
        UseCases::CalculateVisibleTilesUseCase useCase;
        Core::Viewport vp(100.0, 100.0, -1, 500, 500); // Invalid zoom
        auto tiles = useCase.execute(vp);
        QVERIFY(tiles.empty());

        Core::Viewport vp2(100.0, 100.0, 3, 0, 0); // Zero dimensions
        auto tiles2 = useCase.execute(vp2);
        QVERIFY(tiles2.empty());
    }
};
