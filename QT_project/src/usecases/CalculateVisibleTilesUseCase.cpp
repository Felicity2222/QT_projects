#include "CalculateVisibleTilesUseCase.h"
#include "core/GeoMath.h"
#include <cmath>
#include <algorithm>

namespace UseCases {

std::vector<Core::TileId> CalculateVisibleTilesUseCase::execute(const Core::Viewport& viewport) const {
    std::vector<Core::TileId> result;
    if (viewport.zoom < 0 || viewport.viewWidth <= 0 || viewport.viewHeight <= 0) {
        return result;
    }

    const int maxTileCount = 1 << viewport.zoom;
    const double tileSize = static_cast<double>(Core::GeoMath::TILE_SIZE);

    const int minTileX = std::max(0, static_cast<int>(std::floor(viewport.left() / tileSize)));
    const int maxTileX = std::min(maxTileCount - 1, static_cast<int>(std::floor(viewport.right() / tileSize)));

    const int minTileY = std::max(0, static_cast<int>(std::floor(viewport.top() / tileSize)));
    const int maxTileY = std::min(maxTileCount - 1, static_cast<int>(std::floor(viewport.bottom() / tileSize)));

    if (minTileX > maxTileX || minTileY > maxTileY) {
        return result;
    }

    const double centerTileX = viewport.centerX / tileSize;
    const double centerTileY = viewport.centerY / tileSize;

    struct TileWithDist {
        Core::TileId id;
        double distSq;
    };

    std::vector<TileWithDist> scoredTiles;
    scoredTiles.reserve((maxTileX - minTileX + 1) * (maxTileY - minTileY + 1));

    for (int y = minTileY; y <= maxTileY; ++y) {
        for (int x = minTileX; x <= maxTileX; ++x) {
            const double tileCenterX = x + 0.5;
            const double tileCenterY = y + 0.5;
            const double dx = tileCenterX - centerTileX;
            const double dy = tileCenterY - centerTileY;
            const double distSq = dx * dx + dy * dy;

            scoredTiles.push_back({Core::TileId(viewport.zoom, x, y), distSq});
        }
    }

    // Sort Center-First: tiles closer to center have smaller distSq
    std::sort(scoredTiles.begin(), scoredTiles.end(), [](const TileWithDist& a, const TileWithDist& b) {
        return a.distSq < b.distSq;
    });

    result.reserve(scoredTiles.size());
    for (const auto& item : scoredTiles) {
        result.push_back(item.id);
    }

    return result;
}

} // namespace UseCases
