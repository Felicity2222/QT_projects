#pragma once

#include "core/Viewport.h"
#include "core/TileId.h"
#include <vector>

namespace UseCases {

/**
 * @brief Use Case for determining which tiles are visible in the given Viewport,
 * ordered by importance (center-first prioritization).
 * 
 * Thread Safety: Stateless pure use case, reentrant and thread-safe.
 */
class CalculateVisibleTilesUseCase {
public:
    CalculateVisibleTilesUseCase() = default;

    /**
     * @brief Computes visible tile coordinates sorted from center outward.
     * 
     * @param viewport The current camera viewport.
     * @return List of TileId structures that intersect the viewport, sorted center-first.
     */
    std::vector<Core::TileId> execute(const Core::Viewport& viewport) const;
};

} // namespace UseCases
