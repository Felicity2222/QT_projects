#pragma once

#include "GeoPoint.h"
#include <string>
#include <cstdint>

namespace Core {


struct MapMarker {
    int64_t id = 0;
    GeoPoint position;
    std::string title;
    std::string description;
    uint32_t colorRgba = 0xE63946FF;

    MapMarker() = default;
    MapMarker(int64_t markerId, GeoPoint pos, std::string name, std::string desc = "", uint32_t color = 0xE63946FF)
        : id(markerId), position(pos), title(std::move(name)), description(std::move(desc)), colorRgba(color) {}

    bool isValid() const noexcept {
        return id > 0 && position.isValid();
    }

    bool operator==(const MapMarker& other) const noexcept {
        return id == other.id;
    }
};

}
