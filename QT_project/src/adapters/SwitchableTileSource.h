#pragma once

#include "usecases/interfaces/ITileSource.h"
#include "LocalProceduralTileSource.h"
#include "NetworkTileSource.h"
#include "DiskTileCache.h"
#include "CachedTileSource.h"
#include <memory>
#include <atomic>
#include <unordered_map>
#include <mutex>

namespace Adapters {

class SwitchableTileSource : public UseCases::ITileSource {
public:
    enum class SourceMode {
        Procedural = 0,
        OpenStreetMap = 1,
        CartoDbDark = 2,
        DarkCanvas = 2,
        Topographic = 3
    };

    SwitchableTileSource();
    ~SwitchableTileSource() override = default;

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& id,
        const UseCases::ICancellationToken& token) override;

    void setMode(SourceMode mode);
    SourceMode currentMode() const noexcept;

    std::shared_ptr<LocalProceduralTileSource> proceduralSource() const noexcept {
        return m_proceduralSource;
    }

    std::shared_ptr<DiskTileCache> diskCache() const noexcept {
        return m_diskCache;
    }

    void clearDiskCache();

    void registerSource(SourceMode mode, std::shared_ptr<UseCases::ITileSource> source);

private:
    std::atomic<SourceMode> m_activeMode{SourceMode::Procedural};
    mutable std::mutex m_sourcesMutex;
    std::unordered_map<SourceMode, std::shared_ptr<UseCases::ITileSource>> m_sources;
    std::shared_ptr<LocalProceduralTileSource> m_proceduralSource;
    std::shared_ptr<DiskTileCache> m_diskCache;
};

}
