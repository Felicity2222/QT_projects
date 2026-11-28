#pragma once

#include "TileId.h"

namespace Core {

class GeoMath {
public:
    static constexpr int TILE_SIZE = 256;
    static constexpr double MIN_LAT = -85.05112878;
    static constexpr double MAX_LAT = 85.05112878;
    static constexpr double MIN_LON = -180.0;
    static constexpr double MAX_LON = 180.0;

    static double worldSize(int zoom) noexcept;

    static void latLonToWorldPixels(double lat, double lon, int zoom, double& outWorldX, double& outWorldY) noexcept;

    static void worldPixelsToLatLon(double worldX, double worldY, int zoom, double& outLat, double& outLon) noexcept;

    static double worldPixelsToTileCoord(double worldPixel) noexcept;

    static int clampTileCoord(int coord, int zoom) noexcept;

    static double clampWorldPixels(double pixel, int zoom) noexcept;
};

}
