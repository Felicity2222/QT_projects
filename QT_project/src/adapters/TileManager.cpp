#include "TileManager.h"
#include <QMetaObject>

namespace Adapters {

TileManager::TileManager(
    std::shared_ptr<UseCases::TilePipelineCoordinator> coordinator,
    QObject* parent)
    : QObject(parent)
    , m_coordinator(std::move(coordinator))
    , m_calculateVisibleUseCase(std::make_unique<UseCases::CalculateVisibleTilesUseCase>()) {

    qRegisterMetaType<Core::TileId>("Core::TileId");
}

TileManager::~TileManager() {
    clearCache();
}

void TileManager::updateViewport(const Core::Viewport& viewport) {
    if (!m_coordinator || !m_calculateVisibleUseCase) {
        return;
    }

    if (m_currentZoom != viewport.zoom) {
        cancelTokensExceptZoom(viewport.zoom);
        m_currentZoom = viewport.zoom;
    }

    auto activeToken = getOrCreateTokenForZoom(viewport.zoom);
    const auto visibleTiles = m_calculateVisibleUseCase->execute(viewport);

    const int basePriority = 10000;
    int index = 0;

    for (const auto& tileId : visibleTiles) {
        if (m_coordinator->cache() && m_coordinator->cache()->contains(tileId)) {
            continue;
        }

        const int priority = std::max(0, basePriority - (index * 10));
        ++index;

        m_coordinator->requestTile(
            tileId,
            priority,
            activeToken,
            [this](const Core::TileId& id, const Core::TileData& data) {
                QMetaObject::invokeMethod(this, [this, id, data]() {
                    if (data.isValid()) {
                        QImage img(data.data(), data.width(), data.height(), QImage::Format_RGBA8888);
                        emit tileReady(id, img.copy());
                        emit statsChanged(inFlightCount(), cacheSize());
                    }
                }, Qt::QueuedConnection);
            });
    }

    emit statsChanged(inFlightCount(), cacheSize());
}

std::optional<QImage> TileManager::getCachedImage(const Core::TileId& id) const {
    if (!m_coordinator) {
        return std::nullopt;
    }
    auto dataOpt = m_coordinator->getFromCache(id);
    if (dataOpt.has_value() && dataOpt->isValid()) {
        QImage img(dataOpt->data(), dataOpt->width(), dataOpt->height(), QImage::Format_RGBA8888);
        return img.copy();
    }
    return std::nullopt;
}

void TileManager::clearCache() {
    if (m_coordinator) {
        m_coordinator->cancelAll();
        if (m_coordinator->cache()) {
            m_coordinator->cache()->clear();
        }
    }
    for (auto& pair : m_zoomTokens) {
        if (pair.second) {
            pair.second->cancel();
        }
    }
    m_zoomTokens.clear();
    emit statsChanged(inFlightCount(), cacheSize());
}

int TileManager::inFlightCount() const {
    if (m_coordinator && m_coordinator->inFlightTracker()) {
        return static_cast<int>(m_coordinator->inFlightTracker()->count());
    }
    return 0;
}

int TileManager::cacheSize() const {
    if (m_coordinator && m_coordinator->cache()) {
        return static_cast<int>(m_coordinator->cache()->size());
    }
    return 0;
}

std::shared_ptr<UseCases::CancellationToken> TileManager::getOrCreateTokenForZoom(int zoom) {
    auto it = m_zoomTokens.find(zoom);
    if (it != m_zoomTokens.end()) {
        if (it->second->isCancelled()) {
            it->second->reset();
        }
        return it->second;
    }
    auto token = std::make_shared<UseCases::CancellationToken>();
    m_zoomTokens[zoom] = token;
    return token;
}

void TileManager::cancelTokensExceptZoom(int activeZoom) {
    for (auto& pair : m_zoomTokens) {
        if (pair.first != activeZoom && pair.second) {
            pair.second->cancel();
        }
    }
}

}
