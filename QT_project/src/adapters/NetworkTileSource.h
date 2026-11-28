#pragma once

#include "usecases/interfaces/ITileSource.h"
#include <string>

namespace Adapters {

class NetworkTileSource : public UseCases::ITileSource {
public:
    explicit NetworkTileSource(
        std::string urlTemplate,
        std::string userAgent = "QtTileMapApp/1.0 (educational clean architecture demo)");

    ~NetworkTileSource() override = default;

    std::optional<Core::TileData> fetchTile(
        const Core::TileId& id,
        const UseCases::ICancellationToken& token) override;

    const std::string& urlTemplate() const noexcept { return m_urlTemplate; }

private:
    std::string m_urlTemplate;
    std::string m_userAgent;
};

}
