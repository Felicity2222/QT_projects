#pragma once

#include "usecases/interfaces/ITileSource.h"
#include "DiskTileCache.h"
#include <memory>
#include <string>

namespace Adapters {

/**
 * @brief Decorator wrapping an ITileSource with transparent L3 persistent disk caching.
 * 
 * Flow:
 * 1. Checks DiskTileCache for the tile file.
 * 2. On disk hit: returns tile immediately without performing network calls.
 * 3. On disk miss: delegates to inner ITileSource (e.g. NetworkTileSource).
 * 4. Saves freshly fetched tile to DiskTileCache for subsequent requests.
 * 
 * Thread Safety: Fully thread-safe.
 */
class CachedTileSource : public UseCases::ITileSource {
public:
    CachedTileSource(
        std::string sourceId,
        std::shared_ptr<UseCases::ITileSource> innerSource,
        std::shared_ptr<DiskTileCache> diskCache);

    ~CachedTileSource() override = default;

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& id, 
        const UseCases::ICancellationToken& token) override;

    const std::string& sourceId() const noexcept { return m_sourceId; }
    std::shared_ptr<DiskTileCache> diskCache() const noexcept { return m_diskCache; }
    std::shared_ptr<UseCases::ITileSource> innerSource() const noexcept { return m_innerSource; }

private:
    std::string m_sourceId;
    std::shared_ptr<UseCases::ITileSource> m_innerSource;
    std::shared_ptr<DiskTileCache> m_diskCache;
};

} // namespace Adapters
