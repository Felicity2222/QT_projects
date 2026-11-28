#pragma once

#include "core/TileId.h"
#include "core/TileData.h"
#include <string>
#include <optional>
#include <cstdint>
#include <mutex>

namespace Adapters {

class DiskTileCache {
public:
    static constexpr uint64_t DEFAULT_MAX_SIZE_BYTES = 150ULL * 1024ULL * 1024ULL;

    explicit DiskTileCache(
        std::string cacheRootPath = "",
        uint64_t maxSizeBytes = DEFAULT_MAX_SIZE_BYTES);

    ~DiskTileCache() = default;

    std::optional<Core::TileData> get(const std::string& sourceId, const Core::TileId& id) const;

    void put(const std::string& sourceId, const Core::TileId& id, const Core::TileData& data);

    bool contains(const std::string& sourceId, const Core::TileId& id) const;

    void clear();

    uint64_t currentDiskUsageBytes() const;

    uint64_t maxDiskUsageBytes() const noexcept { return m_maxSizeBytes; }

    const std::string& cacheRootPath() const noexcept { return m_cacheRoot; }

    void enforceQuota();

private:
    std::string m_cacheRoot;
    uint64_t m_maxSizeBytes;
    mutable std::mutex m_mutex;

    std::string buildFilePath(const std::string& sourceId, const Core::TileId& id) const;
};

}
