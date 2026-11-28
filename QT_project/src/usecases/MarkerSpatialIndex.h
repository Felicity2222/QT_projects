#pragma once

#include "core/MapMarker.h"
#include "core/Viewport.h"
#include <vector>
#include <unordered_map>
#include <mutex>
#include <optional>

namespace UseCases {

/**
 * @brief Thread-safe spatial index and repository for vector map markers.
 * 
 * Provides:
 * - Spatial bounding-box query for markers currently intersecting the camera Viewport.
 * - Proximity hit-testing for mouse clicks and cursor hovers.
 * - Thread-safe insertion and deletion.
 * 
 * Thread Safety: Fully thread-safe via internal mutex.
 */
class MarkerSpatialIndex {
public:
    MarkerSpatialIndex() = default;
    ~MarkerSpatialIndex() = default;

    /**
     * @brief Adds or replaces a marker in the index.
     * Thread Safety: Thread-safe.
     */
    void addMarker(Core::MapMarker marker);

    /**
     * @brief Removes a marker by ID.
     * Thread Safety: Thread-safe.
     */
    bool removeMarker(int64_t id);

    /**
     * @brief Clears all markers.
     * Thread Safety: Thread-safe.
     */
    void clear();

    /**
     * @brief Returns total count of indexed markers.
     * Thread Safety: Thread-safe.
     */
    size_t size() const;

    /**
     * @brief Queries all markers that fall within the specified Viewport.
     * Thread Safety: Thread-safe.
     */
    std::vector<Core::MapMarker> findVisibleMarkers(const Core::Viewport& viewport) const;

    /**
     * @brief Proximity search: finds the closest marker to world coordinates within radius.
     * Thread Safety: Thread-safe.
     */
    std::optional<Core::MapMarker> findMarkerAt(
        double worldX, 
        double worldY, 
        double radiusPixels, 
        int zoom) const;

private:
    mutable std::mutex m_mutex;
    std::unordered_map<int64_t, Core::MapMarker> m_markers;
};

} // namespace UseCases
