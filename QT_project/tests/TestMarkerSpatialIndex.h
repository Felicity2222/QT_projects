#pragma once

#include <QObject>
#include <QTest>
#include "usecases/MarkerSpatialIndex.h"
#include "core/GeoMath.h"

class TestMarkerSpatialIndex : public QObject {
    Q_OBJECT

private slots:
    void testAddAndRemove() {
        UseCases::MarkerSpatialIndex index;
        QCOMPARE(index.size(), static_cast<size_t>(0));

        Core::MapMarker m1(10, Core::GeoPoint(55.75, 37.62), "Moscow");
        Core::MapMarker m2(20, Core::GeoPoint(48.85, 2.35), "Paris");

        index.addMarker(m1);
        index.addMarker(m2);
        QCOMPARE(index.size(), static_cast<size_t>(2));

        QVERIFY(index.removeMarker(10));
        QCOMPARE(index.size(), static_cast<size_t>(1));
        QVERIFY(!index.removeMarker(10)); // Already removed
    }

    void testFindVisibleMarkers() {
        UseCases::MarkerSpatialIndex index;
        // Marker 1: Moscow
        index.addMarker(Core::MapMarker(1, Core::GeoPoint(55.7558, 37.6173), "Moscow"));
        // Marker 2: Tokyo (far away)
        index.addMarker(Core::MapMarker(2, Core::GeoPoint(35.6762, 139.6503), "Tokyo"));

        // Viewport focused on Moscow at zoom level 6
        const int zoom = 6;
        double moscowWx = 0.0;
        double moscowWy = 0.0;
        Core::GeoMath::latLonToWorldPixels(55.7558, 37.6173, zoom, moscowWx, moscowWy);

        Core::Viewport vp(moscowWx, moscowWy, zoom, 600, 600);

        auto visible = index.findVisibleMarkers(vp);
        QCOMPARE(visible.size(), static_cast<size_t>(1));
        QCOMPARE(visible[0].id, 1);
        QCOMPARE(visible[0].title, std::string("Moscow"));
    }

    void testFindMarkerAtHitTest() {
        UseCases::MarkerSpatialIndex index;
        index.addMarker(Core::MapMarker(42, Core::GeoPoint(55.7558, 37.6173), "Kremlin"));

        const int zoom = 5;
        double wx = 0.0;
        double wy = 0.0;
        Core::GeoMath::latLonToWorldPixels(55.7558, 37.6173, zoom, wx, wy);

        // Near hit test (within 10 px radius of actual point)
        auto hit = index.findMarkerAt(wx + 4.0, wy - 3.0, 15.0, zoom);
        QVERIFY(hit.has_value());
        QCOMPARE(hit->id, 42);

        // Far hit test (beyond radius)
        auto miss = index.findMarkerAt(wx + 80.0, wy + 80.0, 15.0, zoom);
        QVERIFY(!miss.has_value());
    }
};
