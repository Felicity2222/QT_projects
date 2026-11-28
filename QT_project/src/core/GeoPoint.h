#pragma once

#include <cmath>

namespace Core {

struct GeoPoint {
    double lat = 0.0;
    double lon = 0.0;

    constexpr GeoPoint() noexcept = default;
    constexpr GeoPoint(double latitude, double longitude) noexcept
        : lat(latitude), lon(longitude) {}

    bool isValid() const noexcept {
        return (lat >= -85.05112878 && lat <= 85.05112878) &&
               (lon >= -180.0 && lon <= 180.0);
    }

    constexpr bool operator==(const GeoPoint& other) const noexcept {
        return std::abs(lat - other.lat) < 1e-7 && std::abs(lon - other.lon) < 1e-7;
    }

    constexpr bool operator!=(const GeoPoint& other) const noexcept {
        return !(*this == other);
    }
};

}
