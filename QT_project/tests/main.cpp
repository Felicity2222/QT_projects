#include <QCoreApplication>
#include <QTest>
#include "TestGeoMath.h"
#include "TestCalculateVisibleTiles.h"
#include "TestLRUCache.h"
#include "TestInFlightTracker.h"
#include "TestTilePipelineCoordinator.h"
#include "TestSwitchableTileSource.h"
#include "TestDiskTileCache.h"
#include "TestKinematicsAndFallback.h"
#include "TestMarkerSpatialIndex.h"
#include "TestMemoryBufferPool.h"

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    int status = 0;

    {
        TestGeoMath tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestCalculateVisibleTiles tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestLRUCache tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestInFlightTracker tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestTilePipelineCoordinator tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestSwitchableTileSource tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestDiskTileCache tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestKinematicsAndFallback tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestMarkerSpatialIndex tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestMemoryBufferPool tc;
        status |= QTest::qExec(&tc, argc, argv);
    }

    return status;
}
