#pragma once

#include <QObject>
#include <QTest>
#include "core/GeoMath.h"

class TestGeoMath : public QObject {
    Q_OBJECT

private slots:
    void testWorldSize() {
        QCOMPARE(Core::GeoMath::worldSize(0), 256.0);
        QCOMPARE(Core::GeoMath::worldSize(1), 512.0);
        QCOMPARE(Core::GeoMath::worldSize(2), 1024.0);
        QCOMPARE(Core::GeoMath::worldSize(10), 256.0 * 1024.0);
    }

    void testLatLonRoundtrip() {
        const double originalLat = 55.7558; // Moscow
        const double originalLon = 37.6173;
        const int zoom = 10;

        double worldX = 0.0;
        double worldY = 0.0;
        Core::GeoMath::latLonToWorldPixels(originalLat, originalLon, zoom, worldX, worldY);

        double recoveredLat = 0.0;
        double recoveredLon = 0.0;
        Core::GeoMath::worldPixelsToLatLon(worldX, worldY, zoom, recoveredLat, recoveredLon);

        QVERIFY(std::abs(recoveredLat - originalLat) < 0.0001);
        QVERIFY(std::abs(recoveredLon - originalLon) < 0.0001);
    }

    void testClampCoords() {
        QCOMPARE(Core::GeoMath::clampTileCoord(-5, 3), 0);
        QCOMPARE(Core::GeoMath::clampTileCoord(100, 3), 7);
        QCOMPARE(Core::GeoMath::clampTileCoord(4, 3), 4);
    }
};
