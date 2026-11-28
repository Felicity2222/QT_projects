#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace Core {


struct TileId {
    int zoom = 0;
    int x = 0;
    int y = 0;

    constexpr TileId() noexcept = default;
    constexpr TileId(int z, int xCoord, int yCoord) noexcept
        : zoom(z), x(xCoord), y(yCoord) {}


    TileId getParent() const noexcept;


    bool isValid(int maxZoom = 19) const noexcept;


    std::string toString() const;

    constexpr bool operator==(const TileId& other) const noexcept {
        return zoom == other.zoom && x == other.x && y == other.y;
    }

    constexpr bool operator!=(const TileId& other) const noexcept {
        return !(*this == other);
    }

    constexpr bool operator<(const TileId& other) const noexcept {
        if (zoom != other.zoom) return zoom < other.zoom;
        if (x != other.x) return x < other.x;
        return y < other.y;
    }
};

}

namespace std {
    template <>
    struct hash<Core::TileId> {
        size_t operator()(const Core::TileId& id) const noexcept {
            // High quality hash combination
            size_t h1 = std::hash<int>{}(id.zoom);
            size_t h2 = std::hash<int>{}(id.x);
            size_t h3 = std::hash<int>{}(id.y);
            return h1 ^ (h2 << 1) ^ (h3 << 2);
        }
    };
}
