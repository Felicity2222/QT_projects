#pragma once

#include "usecases/interfaces/ITileSource.h"
#include <atomic>

namespace Adapters {

class LocalProceduralTileSource : public UseCases::ITileSource {
public:
    explicit LocalProceduralTileSource(int simulatedLatencyMs = 30);
    ~LocalProceduralTileSource() override = default;

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& id,
        const UseCases::ICancellationToken& token) override;

    void setSimulatedLatencyMs(int latencyMs) noexcept {
        m_latencyMs.store(latencyMs >= 0 ? latencyMs : 0, std::memory_order_relaxed);
    }

    int simulatedLatencyMs() const noexcept {
        return m_latencyMs.load(std::memory_order_relaxed);
    }

private:
    std::atomic<int> m_latencyMs;
};

}
