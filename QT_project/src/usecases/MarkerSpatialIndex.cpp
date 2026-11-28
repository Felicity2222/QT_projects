#include "MarkerSpatialIndex.h"
#include "core/GeoMath.h"
#include <cmath>

namespace UseCases {

void MarkerSpatialIndex::addMarker(Core::MapMarker marker) {
    if (!marker.isValid()) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_markers[marker.id] = std::move(marker);
}

bool MarkerSpatialIndex::removeMarker(int64_t id) {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_markers.erase(id) > 0;
}

void MarkerSpatialIndex::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_markers.clear();
}

size_t MarkerSpatialIndex::size() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_markers.size();
}

std::vector<Core::MapMarker> MarkerSpatialIndex::findVisibleMarkers(const Core::Viewport& viewport) const {
    std::vector<Core::MapMarker> visible;
    if (viewport.zoom < 0) {
        return visible;
    }

    // Margin around viewport to include markers whose icons protrude over the edge
    constexpr double margin = 48.0;
    const double left = viewport.left() - margin;
    const double right = viewport.right() + margin;
    const double top = viewport.top() - margin;
    const double bottom = viewport.bottom() + margin;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_markers) {
        const auto& marker = pair.second;
        double wx = 0.0;
        double wy = 0.0;
        Core::GeoMath::latLonToWorldPixels(marker.position.lat, marker.position.lon, viewport.zoom, wx, wy);

        if (wx >= left && wx <= right && wy >= top && wy <= bottom) {
            visible.push_back(marker);
        }
    }

    return visible;
}

std::optional<Core::MapMarker> MarkerSpatialIndex::findMarkerAt(
    double worldX, 
    double worldY, 
    double radiusPixels, 
    int zoom) const {
    
    if (zoom < 0 || radiusPixels <= 0.0) {
        return std::nullopt;
    }

    const double radiusSq = radiusPixels * radiusPixels;
    double closestDistSq = radiusSq + 1.0;
    std::optional<Core::MapMarker> found;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_markers) {
        const auto& marker = pair.second;
        double wx = 0.0;
        double wy = 0.0;
        Core::GeoMath::latLonToWorldPixels(marker.position.lat, marker.position.lon, zoom, wx, wy);

        const double dx = wx - worldX;
        const double dy = wy - worldY;
        const double distSq = dx * dx + dy * dy;

        if (distSq <= radiusSq && distSq < closestDistSq) {
            closestDistSq = distSq;
            found = marker;
        }
    }

    return found;
}

} // namespace UseCases
