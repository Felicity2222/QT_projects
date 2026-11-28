#pragma once

#include "core/TileId.h"
#include "core/TileData.h"
#include "ICancellationToken.h"
#include <optional>

namespace UseCases {

/**
 * @brief Abstract interface representing a tile provider (local procedural generator, network OSM, or disk cache).
 * 
 * Implementations are decoupled from business logic and injected at runtime.
 * 
 * Thread Safety: Implementations must be reentrant and thread-safe, as fetchTile
 * may be invoked simultaneously across multiple worker threads.
 */
class ITileSource {
public:
    virtual ~ITileSource() = default;

    /**
     * @brief Fetches or generates tile data for the specified TileId.
     * 
     * @param id The tile coordinate (z/x/y).
     * @param token Cancellation token checked periodically to abort work early.
     * @return std::optional with TileData if succeeded, or std::nullopt if cancelled/failed.
     * 
     * Thread Safety: Must be thread-safe / reentrant.
     */
    virtual std::optional<Core::TileData> fetchTile(
        const Core::TileId& id, 
        const ICancellationToken& token) = 0;
};

} // namespace UseCases
