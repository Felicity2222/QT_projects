#include "CachedTileSource.h"
#include <utility>

namespace Adapters {

CachedTileSource::CachedTileSource(
    std::string sourceId,
    std::shared_ptr<UseCases::ITileSource> innerSource,
    std::shared_ptr<DiskTileCache> diskCache)
    : m_sourceId(std::move(sourceId))
    , m_innerSource(std::move(innerSource))
    , m_diskCache(std::move(diskCache)) {
}

std::optional<Core::TileData> CachedTileSource::fetchTile(
    const Core::TileId& id,
    const UseCases::ICancellationToken& token) {

    if (token.isCancelled()) {
        return std::nullopt;
    }

    if (m_diskCache) {
        auto diskResult = m_diskCache->get(m_sourceId, id);
        if (diskResult.has_value() && diskResult->isValid()) {
            return diskResult;
        }
    }

    if (token.isCancelled()) {
        return std::nullopt;
    }

    if (!m_innerSource) {
        return std::nullopt;
    }

    auto fetched = m_innerSource->fetchTile(id, token);

    if (fetched.has_value() && fetched->isValid() && !token.isCancelled()) {
        if (m_diskCache) {
            m_diskCache->put(m_sourceId, id, *fetched);
        }
    }

    return fetched;
}

}
