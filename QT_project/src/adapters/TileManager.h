#pragma once

#include <QObject>
#include <QImage>
#include "core/TileId.h"
#include "core/Viewport.h"
#include "usecases/TilePipelineCoordinator.h"
#include "usecases/CalculateVisibleTilesUseCase.h"
#include "usecases/CancellationToken.h"
#include <memory>
#include <unordered_map>

namespace Adapters {

class TileManager : public QObject {
    Q_OBJECT

public:
    explicit TileManager(
        std::shared_ptr<UseCases::TilePipelineCoordinator> coordinator,
        QObject* parent = nullptr);

    ~TileManager() override;

    void updateViewport(const Core::Viewport& viewport);

    std::optional<QImage> getCachedImage(const Core::TileId& id) const;

    void clearCache();

    int inFlightCount() const;

    int cacheSize() const;

signals:
    void tileReady(const Core::TileId& id, const QImage& image);

    void statsChanged(int inFlightCount, int cacheSize);

private:
    std::shared_ptr<UseCases::TilePipelineCoordinator> m_coordinator;
    std::unique_ptr<UseCases::CalculateVisibleTilesUseCase> m_calculateVisibleUseCase;

    int m_currentZoom = -1;
    std::unordered_map<int, std::shared_ptr<UseCases::CancellationToken>> m_zoomTokens;

    std::shared_ptr<UseCases::CancellationToken> getOrCreateTokenForZoom(int zoom);
    void cancelTokensExceptZoom(int activeZoom);
};

}
