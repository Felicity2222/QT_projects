cmake_minimum_required(VERSION 3.20)
project(TileMapApp VERSION 1.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable Qt MOC, RCC, and UIC automations
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Strict warning flags for educational quality
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4 /permissive-)
endif()

# Sanitizers configuration for stress-testing
option(ENABLE_TSAN "Enable ThreadSanitizer (-fsanitize=thread)" OFF)
option(ENABLE_ASAN "Enable AddressSanitizer (-fsanitize=address)" OFF)

if(ENABLE_TSAN AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
endif()

if(ENABLE_ASAN AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

# Find Qt 6 modules
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Test Network)

# -----------------------------------------------------------------------------
# Layer 1: Entities (Core) - Zero Qt dependencies
# -----------------------------------------------------------------------------
add_library(TileMapCore STATIC
    src/core/TileId.h
    src/core/TileId.cpp
    src/core/TileData.h
    src/core/Viewport.h
    src/core/GeoPoint.h
    src/core/MapMarker.h
    src/core/GeoMath.h
    src/core/GeoMath.cpp
)
target_include_directories(TileMapCore PUBLIC src)

# -----------------------------------------------------------------------------
# Layer 2: Use Cases - Pure C++ and interfaces, zero Qt dependencies
# -----------------------------------------------------------------------------
add_library(TileMapUseCases STATIC
    src/usecases/interfaces/ICancellationToken.h
    src/usecases/interfaces/ITileSource.h
    src/usecases/interfaces/ITileCache.h
    src/usecases/interfaces/ITaskRunner.h
    src/usecases/CancellationToken.h
    src/usecases/CancellationToken.cpp
    src/usecases/CalculateVisibleTilesUseCase.h
    src/usecases/CalculateVisibleTilesUseCase.cpp
    src/usecases/LRUCache.h
    src/usecases/InFlightTracker.h
    src/usecases/TilePipelineCoordinator.h
    src/usecases/TilePipelineCoordinator.cpp
    src/usecases/MarkerSpatialIndex.h
    src/usecases/MarkerSpatialIndex.cpp
    src/usecases/MemoryBufferPool.h
    src/usecases/MemoryBufferPool.cpp
)
target_include_directories(TileMapUseCases PUBLIC src)
target_link_libraries(TileMapUseCases PUBLIC TileMapCore)

# -----------------------------------------------------------------------------
# Layer 3: Interface Adapters - Qt bridges (Core, Gui, Network)
# -----------------------------------------------------------------------------
add_library(TileMapAdapters STATIC
    src/adapters/QtTaskRunner.h
    src/adapters/QtTaskRunner.cpp
    src/adapters/LocalProceduralTileSource.h
    src/adapters/LocalProceduralTileSource.cpp
    src/adapters/NetworkTileSource.h
    src/adapters/NetworkTileSource.cpp
    src/adapters/DiskTileCache.h
    src/adapters/DiskTileCache.cpp
    src/adapters/CachedTileSource.h
    src/adapters/CachedTileSource.cpp
    src/adapters/SwitchableTileSource.h
    src/adapters/SwitchableTileSource.cpp
    src/adapters/TileManager.h
    src/adapters/TileManager.cpp
)
target_include_directories(TileMapAdapters PUBLIC src)
target_link_libraries(TileMapAdapters PUBLIC
    TileMapUseCases
    Qt6::Core
    Qt6::Gui
    Qt6::Network
)

# -----------------------------------------------------------------------------
# Layer 4: Frameworks & Drivers (Application UI)
# -----------------------------------------------------------------------------
add_executable(TileMapApp
    src/ui/MapWidget.h
    src/ui/MapWidget.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/main.cpp
)
target_include_directories(TileMapApp PRIVATE src)
target_link_libraries(TileMapApp PRIVATE
    TileMapAdapters
    Qt6::Widgets
)

# -----------------------------------------------------------------------------
# Unit Tests
# -----------------------------------------------------------------------------
enable_testing()
add_subdirectory(tests)
