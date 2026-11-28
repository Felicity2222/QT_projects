#include "SwitchableTileSource.h"

namespace Adapters {

SwitchableTileSource::SwitchableTileSource() {
    m_diskCache = std::make_shared<DiskTileCache>();

    m_proceduralSource = std::make_shared<LocalProceduralTileSource>(30);
    registerSource(SourceMode::Procedural, m_proceduralSource);

    auto rawOsm = std::make_shared<NetworkTileSource>(
        "https://tile.openstreetmap.org/{z}/{x}/{y}.png",
        "QtTileMapApp/1.0 (educational multithreading clean architecture demo)");
    auto cachedOsm = std::make_shared<CachedTileSource>("osm", rawOsm, m_diskCache);
    registerSource(SourceMode::OpenStreetMap, cachedOsm);

    auto rawDark = std::make_shared<NetworkTileSource>(
        "https://services.arcgisonline.com/ArcGIS/rest/services/Canvas/World_Dark_Gray_Base/MapServer/tile/{z}/{y}/{x}",
        "QtTileMapApp/1.0 (educational multithreading clean architecture demo)");
    auto cachedDark = std::make_shared<CachedTileSource>("dark_canvas", rawDark, m_diskCache);
    registerSource(SourceMode::DarkCanvas, cachedDark);

    auto rawTopo = std::make_shared<NetworkTileSource>(
        "https://a.tile.opentopomap.org/{z}/{x}/{y}.png",
        "QtTileMapApp/1.0 (educational multithreading clean architecture demo)");
    auto cachedTopo = std::make_shared<CachedTileSource>("opentopo", rawTopo, m_diskCache);
    registerSource(SourceMode::Topographic, cachedTopo);
}

void SwitchableTileSource::registerSource(SourceMode mode, std::shared_ptr<UseCases::ITileSource> source) {
    std::lock_guard<std::mutex> lock(m_sourcesMutex);
    m_sources[mode] = std::move(source);
}

void SwitchableTileSource::setMode(SourceMode mode) {
    m_activeMode.store(mode, std::memory_order_release);
}

SwitchableTileSource::SourceMode SwitchableTileSource::currentMode() const noexcept {
    return m_activeMode.load(std::memory_order_acquire);
}

void SwitchableTileSource::clearDiskCache() {
    if (m_diskCache) {
        m_diskCache->clear();
    }
}

std::optional<Core::TileData> SwitchableTileSource::fetchTile(
    const Core::TileId& id,
    const UseCases::ICancellationToken& token) {

    SourceMode mode = currentMode();
    std::shared_ptr<UseCases::ITileSource> activeSource;

    {
        std::lock_guard<std::mutex> lock(m_sourcesMutex);
        auto it = m_sources.find(mode);
        if (it != m_sources.end()) {
            activeSource = it->second;
        }
    }

    if (!activeSource) {
        return std::nullopt;
    }

    return activeSource->fetchTile(id, token);
}

}
