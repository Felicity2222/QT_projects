#pragma once

#include <QObject>
#include <QTest>
#include <cmath>
#include "core/TileId.h"

class TestKinematicsAndFallback : public QObject {
    Q_OBJECT

private slots:
    void testInertiaVelocityDecay() {
        double vx = 1.5;
        double vy = 1.0;
        constexpr double decay = 0.92;
        int steps = 0;

        while (std::hypot(vx, vy) >= 0.015 && steps < 200) {
            vx *= decay;
            vy *= decay;
            ++steps;
        }

        // Verify that exponential decay stops within expected frame budget (approx 50-70 frames)
        QVERIFY(steps > 30);
        QVERIFY(steps < 100);
        QVERIFY(std::hypot(vx, vy) < 0.015);
    }

    void testBidirectionalFallbackTileCoordinates() {
        // Current tile: z = 3, x = 4, y = 5
        Core::TileId current(3, 4, 5);

        // 1. Over-zoom parent verification (zoom - 1)
        Core::TileId parent = current.getParent();
        QCOMPARE(parent.zoom, 2);
        QCOMPARE(parent.x, 2);
        QCOMPARE(parent.y, 2);

        const int parentQuadX = (current.x % 2) * 128; // 4 % 2 = 0 -> quadrant X = 0
        const int parentQuadY = (current.y % 2) * 128; // 5 % 2 = 1 -> quadrant Y = 128
        QCOMPARE(parentQuadX, 0);
        QCOMPARE(parentQuadY, 128);

        // 2. Under-zoom children verification (zoom + 1)
        const int childZoom = current.zoom + 1; // 4
        const int baseChildX = current.x * 2;   // 8
        const int baseChildY = current.y * 2;   // 10

        Core::TileId c00(childZoom, baseChildX,     baseChildY);     // (4, 8, 10)
        Core::TileId c10(childZoom, baseChildX + 1, baseChildY);     // (4, 9, 10)
        Core::TileId c01(childZoom, baseChildX,     baseChildY + 1); // (4, 8, 11)
        Core::TileId c11(childZoom, baseChildX + 1, baseChildY + 1); // (4, 9, 11)

        // All 4 children must resolve back to current tile as their parent
        QCOMPARE(c00.getParent(), current);
        QCOMPARE(c10.getParent(), current);
        QCOMPARE(c01.getParent(), current);
        QCOMPARE(c11.getParent(), current);
    }
};
