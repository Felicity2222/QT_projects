#pragma once

#include <QWidget>
#include <QPixmap>
#include <QPoint>
#include <QTimer>
#include <QElapsedTimer>
#include <unordered_map>
#include <list>
#include <memory>
#include <optional>
#include "core/Viewport.h"
#include "core/TileId.h"
#include "core/MapMarker.h"
#include "usecases/MarkerSpatialIndex.h"
#include "adapters/TileManager.h"

namespace UI {

class MapWidget : public QWidget {
    Q_OBJECT

public:
    explicit MapWidget(
        std::shared_ptr<Adapters::TileManager> tileManager,
        std::shared_ptr<UseCases::MarkerSpatialIndex> markerIndex = nullptr,
        QWidget* parent = nullptr);

    ~MapWidget() override = default;

    int zoom() const noexcept { return m_viewport.zoom; }
    void setZoom(int zoom);
    void zoomIn();
    void zoomOut();
    void resetView();

    const Core::Viewport& viewport() const noexcept { return m_viewport; }

    void setMarkerIndex(std::shared_ptr<UseCases::MarkerSpatialIndex> index);
    std::shared_ptr<UseCases::MarkerSpatialIndex> markerIndex() const noexcept { return m_markerIndex; }

    void setMarkersVisible(bool visible);
    bool isMarkersVisible() const noexcept { return m_showMarkers; }

    double currentFps() const noexcept { return m_currentFps; }
    double lastRenderTimeMs() const noexcept { return m_lastRenderTimeMs; }

    void clearLocalCache();

signals:
    void viewportChanged(const Core::Viewport& vp);
    void markerClicked(const Core::MapMarker& marker);
    void addMarkerRequested(double lat, double lon);
    void performanceMetricsUpdated(double renderTimeMs, double fps);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private slots:
    void onTileReady(const Core::TileId& id, const QImage& image);
    void onKineticTick();
    void onPipelineThrottleTimeout();
    void onFadeTimerTick();

private:
    struct TileBounds {
        int zoom = -1;
        int minX = -1;
        int maxX = -1;
        int minY = -1;
        int maxY = -1;
        bool operator==(const TileBounds& o) const noexcept {
            return zoom == o.zoom && minX == o.minX && maxX == o.maxX && minY == o.minY && maxY == o.maxY;
        }
        bool operator!=(const TileBounds& o) const noexcept { return !(*this == o); }
    };

    std::shared_ptr<Adapters::TileManager> m_tileManager;
    std::shared_ptr<UseCases::MarkerSpatialIndex> m_markerIndex;
    Core::Viewport m_viewport;

    bool m_showMarkers = true;
    std::optional<int64_t> m_hoveredMarkerId;
    std::optional<int64_t> m_selectedMarkerId;

    int m_fpsFrameCounter = 0;
    qint64 m_fpsWindowStartTime = 0;
    double m_currentFps = 60.0;
    double m_lastRenderTimeMs = 1.0;

    bool m_isDragging = false;
    QPoint m_lastMousePos;
    qint64 m_lastDragTime = 0;
    double m_kineticVx = 0.0;
    double m_kineticVy = 0.0;
    QTimer* m_kineticTimer = nullptr;

    TileBounds m_lastRequestedBounds;
    QTimer* m_pipelineThrottleTimer = nullptr;
    bool m_pipelineUpdatePending = false;

    static constexpr qint64 FADE_DURATION_MS = 150;
    std::unordered_map<Core::TileId, qint64> m_tileFadeStartTimes;
    QTimer* m_fadeTimer = nullptr;

    static constexpr size_t L1_PIXMAP_CACHE_CAPACITY = 1024;
    std::list<std::pair<Core::TileId, QPixmap>> m_pixmapLruList;
    std::unordered_map<Core::TileId, std::list<std::pair<Core::TileId, QPixmap>>::iterator> m_pixmapLookup;

    void putPixmapToL1Cache(const Core::TileId& id, const QPixmap& pixmap);
    std::optional<QPixmap> getPixmapFromL1Cache(const Core::TileId& id);

    TileBounds currentTileBounds() const noexcept;
    void schedulePipelineUpdate(bool immediate = false);

    bool tryDrawUnderZoomFallback(
        QPainter& painter,
        const Core::TileId& id,
        const QRect& tileRect,
        std::unordered_map<Core::TileId, std::optional<QPixmap>>& frameCache);

    void drawMarkerPin(QPainter& painter, const Core::MapMarker& marker, double screenX, double screenY, bool isHovered, bool isSelected);
    void notifyViewportChanged();
    void clampCenter();
};

}
