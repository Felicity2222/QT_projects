#include "GeoMath.h"
#include <cmath>
#include <algorithm>

namespace Core {

namespace {
    constexpr double PI = 3.14159265358979323846;
    constexpr double RAD_TO_DEG = 180.0 / PI;
    constexpr double DEG_TO_RAD = PI / 180.0;
}

double GeoMath::worldSize(int zoom) noexcept {
    if (zoom < 0) zoom = 0;
    return static_cast<double>(TILE_SIZE * (1ULL << zoom));
}

void GeoMath::latLonToWorldPixels(double lat, double lon, int zoom, double& outWorldX, double& outWorldY) noexcept {
    lat = std::clamp(lat, MIN_LAT, MAX_LAT);
    lon = std::clamp(lon, MIN_LON, MAX_LON);

    const double size = worldSize(zoom);
    outWorldX = ((lon + 180.0) / 360.0) * size;

    const double sinLat = std::sin(lat * DEG_TO_RAD);
    // Standard Mercator projection equation
    const double y = 0.5 - std::log((1.0 + sinLat) / (1.0 - sinLat)) / (4.0 * PI);
    outWorldY = y * size;
}

void GeoMath::worldPixelsToLatLon(double worldX, double worldY, int zoom, double& outLat, double& outLon) noexcept {
    const double size = worldSize(zoom);
    if (size <= 0.0) {
        outLat = 0.0;
        outLon = 0.0;
        return;
    }

    const double xNorm = std::clamp(worldX / size, 0.0, 1.0);
    const double yNorm = std::clamp(worldY / size, 0.0, 1.0);

    outLon = xNorm * 360.0 - 180.0;

    const double latRad = std::atan(std::sinh(PI * (1.0 - 2.0 * yNorm)));
    outLat = latRad * RAD_TO_DEG;
}

double GeoMath::worldPixelsToTileCoord(double worldPixel) noexcept {
    return worldPixel / static_cast<double>(TILE_SIZE);
}

int GeoMath::clampTileCoord(int coord, int zoom) noexcept {
    if (zoom < 0) return 0;
    const int maxCoord = (1 << zoom) - 1;
    return std::clamp(coord, 0, maxCoord);
}

double GeoMath::clampWorldPixels(double pixel, int zoom) noexcept {
    const double maxPx = worldSize(zoom);
    return std::clamp(pixel, 0.0, maxPx);
}

} // namespace Core
