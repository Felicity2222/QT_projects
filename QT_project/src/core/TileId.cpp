#include "TileId.h"

namespace Core {

TileId TileId::getParent() const noexcept {
    if (zoom <= 0) {
        return TileId(0, 0, 0);
    }
    return TileId(zoom - 1, x / 2, y / 2);
}

bool TileId::isValid(int maxZoom) const noexcept {
    if (zoom < 0 || zoom > maxZoom) {
        return false;
    }
    const int maxTileCount = 1 << zoom;
    return (x >= 0 && x < maxTileCount && y >= 0 && y < maxTileCount);
}

std::string TileId::toString() const {
    return std::to_string(zoom) + "/" + std::to_string(x) + "/" + std::to_string(y);
}

} // namespace Core
