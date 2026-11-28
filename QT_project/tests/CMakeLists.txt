add_executable(TileMapTests
    main.cpp
    TestGeoMath.h
    TestGeoMath.cpp
    TestCalculateVisibleTiles.h
    TestCalculateVisibleTiles.cpp
    TestLRUCache.h
    TestLRUCache.cpp
    TestInFlightTracker.h
    TestInFlightTracker.cpp
    TestTilePipelineCoordinator.h
    TestTilePipelineCoordinator.cpp
    TestSwitchableTileSource.h
    TestSwitchableTileSource.cpp
    TestDiskTileCache.h
    TestDiskTileCache.cpp
    TestKinematicsAndFallback.h
    TestKinematicsAndFallback.cpp
    TestMarkerSpatialIndex.h
    TestMarkerSpatialIndex.cpp
    TestMemoryBufferPool.h
    TestMemoryBufferPool.cpp
)

target_include_directories(TileMapTests PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(TileMapTests PRIVATE
    TileMapAdapters
    TileMapUseCases
    Qt6::Test
    Qt6::Core
    Qt6::Network
)

add_test(NAME TileMapTests COMMAND TileMapTests)
