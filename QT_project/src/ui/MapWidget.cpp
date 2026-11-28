#include "MapWidget.h"
#include "core/GeoMath.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QDateTime>
#include <cmath>
#include <algorithm>

namespace UI {

MapWidget::MapWidget(
    std::shared_ptr<Adapters::TileManager> tileManager,
    std::shared_ptr<UseCases::MarkerSpatialIndex> markerIndex,
    QWidget* parent)
    : QWidget(parent)
    , m_tileManager(std::move(tileManager))
    , m_markerIndex(std::move(markerIndex)) {
    
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // Initial default viewport: zoom level 3, centered on world center
    m_viewport.zoom = 3;
    const double initialWorldSize = Core::GeoMath::worldSize(m_viewport.zoom);
    m_viewport.centerX = initialWorldSize / 2.0;
    m_viewport.centerY = initialWorldSize / 2.0;

    m_fpsWindowStartTime = QDateTime::currentMSecsSinceEpoch();

    // Kinetic panning inertia timer (60 FPS updates)
    m_kineticTimer = new QTimer(this);
    m_kineticTimer->setInterval(16);
    connect(m_kineticTimer, &QTimer::timeout, this, &MapWidget::onKineticTick);

    // Pipeline request throttle timer (debounces high-frequency mouse drag)
    m_pipelineThrottleTimer = new QTimer(this);
    m_pipelineThrottleTimer->setSingleShot(true);
    connect(m_pipelineThrottleTimer, &QTimer::timeout, this, &MapWidget::onPipelineThrottleTimeout);

    // Dedicated 60 FPS animation timer for smooth tile fade-in
    m_fadeTimer = new QTimer(this);
    m_fadeTimer->setInterval(16);
    connect(m_fadeTimer, &QTimer::timeout, this, &MapWidget::onFadeTimerTick);

    if (m_tileManager) {
        connect(m_tileManager.get(), &Adapters::TileManager::tileReady,
                this, &MapWidget::onTileReady);
    }
}

void MapWidget::setMarkerIndex(std::shared_ptr<UseCases::MarkerSpatialIndex> index) {
    m_markerIndex = std::move(index);
    update();
}

void MapWidget::setMarkersVisible(bool visible) {
    m_showMarkers = visible;
    update();
}

void MapWidget::setZoom(int zoom) {
    if (m_kineticTimer) {
        m_kineticTimer->stop();
    }
    int clampedZoom = std::clamp(zoom, 0, 19);
    if (clampedZoom != m_viewport.zoom) {
        double oldSize = Core::GeoMath::worldSize(m_viewport.zoom);
        double newSize = Core::GeoMath::worldSize(clampedZoom);
        double factor = newSize / oldSize;

        m_viewport.zoom = clampedZoom;
        m_viewport.centerX *= factor;
        m_viewport.centerY *= factor;

        clampCenter();
        notifyViewportChanged();
        update();
    }
}

void MapWidget::zoomIn() {
    setZoom(m_viewport.zoom + 1);
}

void MapWidget::zoomOut() {
    setZoom(m_viewport.zoom - 1);
}

void MapWidget::resetView() {
    if (m_kineticTimer) {
        m_kineticTimer->stop();
    }
    m_viewport.zoom = 2;
    const double size = Core::GeoMath::worldSize(m_viewport.zoom);
    m_viewport.centerX = size / 2.0;
    m_viewport.centerY = size / 2.0;
    clampCenter();
    notifyViewportChanged();
    update();
}

void MapWidget::clearLocalCache() {
    if (m_kineticTimer) {
        m_kineticTimer->stop();
    }
    if (m_pipelineThrottleTimer) {
        m_pipelineThrottleTimer->stop();
    }
    if (m_fadeTimer) {
        m_fadeTimer->stop();
    }
    m_pipelineUpdatePending = false;
    m_lastRequestedBounds = TileBounds{};
    m_pixmapLookup.clear();
    m_pixmapLruList.clear();
    m_tileFadeStartTimes.clear();
    if (m_tileManager) {
        m_tileManager->clearCache();
    }
    notifyViewportChanged();
    update();
}

void MapWidget::onTileReady(const Core::TileId& id, const QImage& image) {
    if (id.zoom == m_viewport.zoom || id.zoom == m_viewport.zoom - 1 || id.zoom == m_viewport.zoom + 1) {
        // Optimization: avoid redundant GPU texture conversion and animation restart if already in L1
        if (m_pixmapLookup.find(id) != m_pixmapLookup.end()) {
            return;
        }

        QPixmap pixmap = QPixmap::fromImage(image);
        putPixmapToL1Cache(id, pixmap);
        m_tileFadeStartTimes[id] = QDateTime::currentMSecsSinceEpoch();
        if (m_fadeTimer && !m_fadeTimer->isActive()) {
            m_fadeTimer->start();
        }
        update();
    }
}

void MapWidget::onKineticTick() {
    constexpr double frameDeltaMs = 16.0;
    m_viewport.centerX -= m_kineticVx * frameDeltaMs;
    m_viewport.centerY -= m_kineticVy * frameDeltaMs;

    m_kineticVx *= 0.92;
    m_kineticVy *= 0.92;

    clampCenter();
    schedulePipelineUpdate(false);
    update();

    if (std::hypot(m_kineticVx, m_kineticVy) < 0.015) {
        m_kineticTimer->stop();
        m_kineticVx = 0.0;
        m_kineticVy = 0.0;
        schedulePipelineUpdate(true);
    }
}

void MapWidget::onPipelineThrottleTimeout() {
    if (m_pipelineUpdatePending) {
        m_pipelineUpdatePending = false;
        notifyViewportChanged();
        m_pipelineThrottleTimer->start(35);
    }
}

void MapWidget::onFadeTimerTick() {
    if (m_tileFadeStartTimes.empty()) {
        m_fadeTimer->stop();
    } else {
        update();
    }
}

MapWidget::TileBounds MapWidget::currentTileBounds() const noexcept {
    const double tileSize = static_cast<double>(Core::GeoMath::TILE_SIZE);
    const int maxTileCount = 1 << m_viewport.zoom;
    return TileBounds{
        m_viewport.zoom,
        std::max(0, static_cast<int>(std::floor(m_viewport.left() / tileSize))),
        std::min(maxTileCount - 1, static_cast<int>(std::floor(m_viewport.right() / tileSize))),
        std::max(0, static_cast<int>(std::floor(m_viewport.top() / tileSize))),
        std::min(maxTileCount - 1, static_cast<int>(std::floor(m_viewport.bottom() / tileSize)))
    };
}

void MapWidget::schedulePipelineUpdate(bool immediate) {
    if (immediate) {
        if (m_pipelineThrottleTimer) {
            m_pipelineThrottleTimer->stop();
        }
        m_pipelineUpdatePending = false;
        notifyViewportChanged();
        return;
    }

    auto bounds = currentTileBounds();
    if (bounds != m_lastRequestedBounds) {
        if (m_pipelineThrottleTimer && !m_pipelineThrottleTimer->isActive()) {
            notifyViewportChanged();
            m_pipelineThrottleTimer->start(35);
        } else {
            m_pipelineUpdatePending = true;
        }
    }
}

void MapWidget::paintEvent(QPaintEvent* /*event*/) {
    QElapsedTimer frameTimer;
    frameTimer.start();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(220, 226, 238));

    const double tileSize = static_cast<double>(Core::GeoMath::TILE_SIZE);
    const int maxTileCount = 1 << m_viewport.zoom;

    const int minTileX = std::max(0, static_cast<int>(std::floor(m_viewport.left() / tileSize)));
    const int maxTileX = std::min(maxTileCount - 1, static_cast<int>(std::floor(m_viewport.right() / tileSize)));

    const int minTileY = std::max(0, static_cast<int>(std::floor(m_viewport.top() / tileSize)));
    const int maxTileY = std::min(maxTileCount - 1, static_cast<int>(std::floor(m_viewport.bottom() / tileSize)));

    const double viewLeft = m_viewport.left();
    const double viewTop = m_viewport.top();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    std::unordered_map<Core::TileId, std::optional<QPixmap>> frameFallbackCache;

    // 1. Render map tiles
    for (int y = minTileY; y <= maxTileY; ++y) {
        for (int x = minTileX; x <= maxTileX; ++x) {
            Core::TileId currentId(m_viewport.zoom, x, y);
            const int screenX = static_cast<int>(std::round(x * tileSize - viewLeft));
            const int screenY = static_cast<int>(std::round(y * tileSize - viewTop));
            const QRect tileRect(screenX, screenY, Core::GeoMath::TILE_SIZE, Core::GeoMath::TILE_SIZE);

            auto pixmapOpt = getPixmapFromL1Cache(currentId);
            if (!pixmapOpt.has_value() && m_tileManager) {
                auto l2Img = m_tileManager->getCachedImage(currentId);
                if (l2Img.has_value()) {
                    QPixmap pm = QPixmap::fromImage(*l2Img);
                    putPixmapToL1Cache(currentId, pm);
                    pixmapOpt = pm;
                }
            }

            if (pixmapOpt.has_value()) {
                auto fadeIt = m_tileFadeStartTimes.find(currentId);
                if (fadeIt != m_tileFadeStartTimes.end()) {
                    qint64 elapsed = now - fadeIt->second;
                    if (elapsed < FADE_DURATION_MS) {
                        double alpha = static_cast<double>(elapsed) / static_cast<double>(FADE_DURATION_MS);
                        
                        if (m_viewport.zoom > 0) {
                            Core::TileId parentId = currentId.getParent();
                            auto parentPm = getPixmapFromL1Cache(parentId);
                            if (parentPm.has_value()) {
                                const int qx = (x % 2) * 128;
                                const int qy = (y % 2) * 128;
                                painter.setOpacity(1.0);
                                painter.drawPixmap(tileRect, *parentPm, QRect(qx, qy, 128, 128));
                            }
                        }

                        painter.setOpacity(alpha);
                        painter.drawPixmap(tileRect, *pixmapOpt);
                    } else {
                        painter.setOpacity(1.0);
                        painter.drawPixmap(tileRect, *pixmapOpt);
                        m_tileFadeStartTimes.erase(fadeIt);
                    }
                } else {
                    painter.setOpacity(1.0);
                    painter.drawPixmap(tileRect, *pixmapOpt);
                }
                continue;
            }

            bool fallbackDrawn = false;
            painter.setOpacity(1.0);

            if (m_viewport.zoom > 0) {
                Core::TileId parentId = currentId.getParent();
                auto parentPm = getPixmapFromL1Cache(parentId);
                if (!parentPm.has_value()) {
                    auto fbIt = frameFallbackCache.find(parentId);
                    if (fbIt != frameFallbackCache.end()) {
                        parentPm = fbIt->second;
                    } else if (m_tileManager) {
                        auto parentImg = m_tileManager->getCachedImage(parentId);
                        if (parentImg.has_value()) {
                            parentPm = QPixmap::fromImage(*parentImg);
                            putPixmapToL1Cache(parentId, *parentPm);
                        }
                        frameFallbackCache[parentId] = parentPm;
                    }
                }

                if (parentPm.has_value()) {
                    const int quadrantX = (x % 2) * 128;
                    const int quadrantY = (y % 2) * 128;
                    painter.drawPixmap(tileRect, *parentPm, QRect(quadrantX, quadrantY, 128, 128));
                    fallbackDrawn = true;
                }
            }

            if (!fallbackDrawn) {
                fallbackDrawn = tryDrawUnderZoomFallback(painter, currentId, tileRect, frameFallbackCache);
            }

            if (!fallbackDrawn) {
                painter.setPen(QPen(QColor(180, 190, 205), 1, Qt::DashLine));
                painter.setBrush(QColor(240, 243, 250));
                painter.drawRect(tileRect);
                painter.setPen(QColor(120, 135, 155));
                painter.drawText(tileRect, Qt::AlignCenter, "Loading...");
            }
        }
    }

    // 2. Render vector markers layer
    if (m_showMarkers && m_markerIndex) {
        painter.setOpacity(1.0);
        auto visibleMarkers = m_markerIndex->findVisibleMarkers(m_viewport);

        for (const auto& marker : visibleMarkers) {
            double wx = 0.0;
            double wy = 0.0;
            Core::GeoMath::latLonToWorldPixels(marker.position.lat, marker.position.lon, m_viewport.zoom, wx, wy);
            const double sx = wx - viewLeft;
            const double sy = wy - viewTop;

            const bool isHovered = (m_hoveredMarkerId == marker.id);
            const bool isSelected = (m_selectedMarkerId == marker.id);

            drawMarkerPin(painter, marker, sx, sy, isHovered, isSelected);
        }
    }

    if (m_tileFadeStartTimes.empty() && m_fadeTimer && m_fadeTimer->isActive()) {
        m_fadeTimer->stop();
    }

    // 3. Center crosshair
    painter.setOpacity(1.0);
    const int cx = width() / 2;
    const int cy = height() / 2;
    painter.setPen(QPen(QColor(255, 60, 60, 200), 2));
    painter.drawLine(cx - 8, cy, cx + 8, cy);
    painter.drawLine(cx, cy - 8, cx, cy + 8);

    // 4. Update performance metrics (FPS & Frame time)
    m_lastRenderTimeMs = static_cast<double>(frameTimer.nsecsElapsed()) / 1000000.0;
    ++m_fpsFrameCounter;
    if (now - m_fpsWindowStartTime >= 1000) {
        m_currentFps = (m_fpsFrameCounter * 1000.0) / static_cast<double>(now - m_fpsWindowStartTime);
        m_fpsFrameCounter = 0;
        m_fpsWindowStartTime = now;
        emit performanceMetricsUpdated(m_lastRenderTimeMs, m_currentFps);
    }
}

void MapWidget::drawMarkerPin(
    QPainter& painter, 
    const Core::MapMarker& marker, 
    double screenX, 
    double screenY, 
    bool isHovered, 
    bool isSelected) {
    
    painter.save();

    // 1. Ground shadow ellipse
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(10, 15, 25, 90));
    painter.drawEllipse(QPointF(screenX, screenY), 8.0, 3.5);

    // 2. Pin shape path
    const double pinHeadY = screenY - 24.0;
    const double radius = (isHovered || isSelected) ? 12.0 : 10.0;

    QPainterPath pinPath;
    pinPath.moveTo(screenX, screenY);
    pinPath.lineTo(screenX - radius * 0.75, pinHeadY + radius * 0.5);
    pinPath.arcTo(screenX - radius, pinHeadY - radius, radius * 2.0, radius * 2.0, -145.0, 290.0);
    pinPath.closeSubpath();

    QColor pinColor = QColor::fromRgba(marker.colorRgba);
    if (isHovered) {
        pinColor = pinColor.lighter(120);
    }

    painter.setBrush(pinColor);
    painter.setPen(QPen(QColor(255, 255, 255, 220), isSelected ? 2.5 : 1.5));
    painter.drawPath(pinPath);

    // Inner white dot
    painter.setBrush(Qt::white);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QPointF(screenX, pinHeadY), radius * 0.38, radius * 0.38);

    // 3. Callout / Tooltip above pin
    if (isHovered || isSelected) {
        QString text = QString::fromStdString(marker.title);
        QFont font("Segoe UI", 9, QFont::Bold);
        QFontMetrics fm(font);
        int textWidth = fm.horizontalAdvance(text);

        QRectF bubbleRect(screenX - (textWidth / 2.0) - 10.0, pinHeadY - radius - 28.0, textWidth + 20.0, 22.0);
        painter.setBrush(QColor(20, 25, 38, 230));
        painter.setPen(QPen(QColor(255, 255, 255, 180), 1.0));
        painter.drawRoundedRect(bubbleRect, 5.0, 5.0);

        painter.setFont(font);
        painter.setPen(Qt::white);
        painter.drawText(bubbleRect, Qt::AlignCenter, text);
    }

    painter.restore();
}

bool MapWidget::tryDrawUnderZoomFallback(
    QPainter& painter, 
    const Core::TileId& id, 
    const QRect& tileRect,
    std::unordered_map<Core::TileId, std::optional<QPixmap>>& frameCache) {
    
    if (id.zoom >= 19) return false;

    const int nextZoom = id.zoom + 1;
    const int childBaseX = id.x * 2;
    const int childBaseY = id.y * 2;

    const Core::TileId children[4] = {
        Core::TileId(nextZoom, childBaseX,     childBaseY),
        Core::TileId(nextZoom, childBaseX + 1, childBaseY),
        Core::TileId(nextZoom, childBaseX,     childBaseY + 1),
        Core::TileId(nextZoom, childBaseX + 1, childBaseY + 1)
    };

    const QRect quadrants[4] = {
        QRect(tileRect.x(),       tileRect.y(),       128, 128),
        QRect(tileRect.x() + 128, tileRect.y(),       128, 128),
        QRect(tileRect.x(),       tileRect.y() + 128, 128, 128),
        QRect(tileRect.x() + 128, tileRect.y() + 128, 128, 128)
    };

    bool anyDrawn = false;
    for (int i = 0; i < 4; ++i) {
        auto childPm = getPixmapFromL1Cache(children[i]);
        if (!childPm.has_value()) {
            auto it = frameCache.find(children[i]);
            if (it != frameCache.end()) {
                childPm = it->second;
            } else if (m_tileManager) {
                auto childImg = m_tileManager->getCachedImage(children[i]);
                if (childImg.has_value()) {
                    childPm = QPixmap::fromImage(*childImg);
                    putPixmapToL1Cache(children[i], *childPm);
                }
                frameCache[children[i]] = childPm;
            }
        }

        if (childPm.has_value()) {
            painter.drawPixmap(quadrants[i], *childPm);
            anyDrawn = true;
        }
    }

    return anyDrawn;
}

void MapWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    m_viewport.viewWidth = event->size().width();
    m_viewport.viewHeight = event->size().height();
    clampCenter();
    notifyViewportChanged();
}

void MapWidget::mousePressEvent(QMouseEvent* event) {
    const double worldX = m_viewport.left() + event->pos().x();
    const double worldY = m_viewport.top() + event->pos().y();

    if (event->button() == Qt::RightButton) {
        double lat = 0.0;
        double lon = 0.0;
        Core::GeoMath::worldPixelsToLatLon(worldX, worldY, m_viewport.zoom, lat, lon);
        emit addMarkerRequested(lat, lon);
        return;
    }

    if (event->button() == Qt::LeftButton) {
        if (m_kineticTimer) {
            m_kineticTimer->stop();
        }
        m_kineticVx = 0.0;
        m_kineticVy = 0.0;

        if (m_showMarkers && m_markerIndex) {
            auto hit = m_markerIndex->findMarkerAt(worldX, worldY + 16.0, 20.0, m_viewport.zoom);
            if (hit.has_value()) {
                m_selectedMarkerId = hit->id;
                emit markerClicked(*hit);
                update();
                return;
            } else {
                if (m_selectedMarkerId.has_value()) {
                    m_selectedMarkerId.reset();
                    update();
                }
            }
        }

        m_isDragging = true;
        m_lastMousePos = event->pos();
        m_lastDragTime = QDateTime::currentMSecsSinceEpoch();
        setCursor(Qt::ClosedHandCursor);
    }
}

void MapWidget::mouseMoveEvent(QMouseEvent* event) {
    if (m_isDragging) {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const qint64 dt = now - m_lastDragTime;
        const QPoint delta = event->pos() - m_lastMousePos;

        if (dt > 0) {
            const double vx = static_cast<double>(delta.x()) / static_cast<double>(dt);
            const double vy = static_cast<double>(delta.y()) / static_cast<double>(dt);
            m_kineticVx = m_kineticVx * 0.35 + vx * 0.65;
            m_kineticVy = m_kineticVy * 0.35 + vy * 0.65;
            m_lastDragTime = now;
        }

        m_lastMousePos = event->pos();
        m_viewport.centerX -= delta.x();
        m_viewport.centerY -= delta.y();

        clampCenter();
        schedulePipelineUpdate(false);
        update();
    } else {
        if (m_showMarkers && m_markerIndex) {
            const double wx = m_viewport.left() + event->pos().x();
            const double wy = m_viewport.top() + event->pos().y();
            auto hit = m_markerIndex->findMarkerAt(wx, wy + 16.0, 18.0, m_viewport.zoom);

            if (hit.has_value()) {
                setCursor(Qt::PointingHandCursor);
                if (m_hoveredMarkerId != hit->id) {
                    m_hoveredMarkerId = hit->id;
                    update();
                }
            } else {
                if (m_hoveredMarkerId.has_value()) {
                    m_hoveredMarkerId.reset();
                    update();
                }
                setCursor(Qt::ArrowCursor);
            }
        }
    }
}

void MapWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = false;
        setCursor(Qt::ArrowCursor);
        schedulePipelineUpdate(true);

        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (now - m_lastDragTime < 100) {
            const double speed = std::hypot(m_kineticVx, m_kineticVy);
            if (speed > 0.08) {
                constexpr double maxSpeed = 2.5;
                if (speed > maxSpeed) {
                    const double scale = maxSpeed / speed;
                    m_kineticVx *= scale;
                    m_kineticVy *= scale;
                }
                m_kineticTimer->start();
            }
        }
    }
}

void MapWidget::wheelEvent(QWheelEvent* event) {
    if (m_kineticTimer) {
        m_kineticTimer->stop();
    }

    const int numDegrees = event->angleDelta().y();
    if (numDegrees == 0) return;

    const int zoomDelta = (numDegrees > 0) ? 1 : -1;
    const int oldZoom = m_viewport.zoom;
    const int newZoom = std::clamp(oldZoom + zoomDelta, 0, 19);

    if (newZoom == oldZoom) return;

    const QPointF mousePos = event->position();
    const double mouseX = mousePos.x();
    const double mouseY = mousePos.y();

    const double worldX = m_viewport.left() + mouseX;
    const double worldY = m_viewport.top() + mouseY;

    const double oldWorldSize = Core::GeoMath::worldSize(oldZoom);
    const double normX = worldX / oldWorldSize;
    const double normY = worldY / oldWorldSize;

    const double newWorldSize = Core::GeoMath::worldSize(newZoom);
    const double newWorldX = normX * newWorldSize;
    const double newWorldY = normY * newWorldSize;

    m_viewport.zoom = newZoom;
    m_viewport.centerX = newWorldX - mouseX + (m_viewport.viewWidth / 2.0);
    m_viewport.centerY = newWorldY - mouseY + (m_viewport.viewHeight / 2.0);

    clampCenter();
    notifyViewportChanged();
    update();
}

void MapWidget::putPixmapToL1Cache(const Core::TileId& id, const QPixmap& pixmap) {
    auto it = m_pixmapLookup.find(id);
    if (it != m_pixmapLookup.end()) {
        it->second->second = pixmap;
        m_pixmapLruList.splice(m_pixmapLruList.begin(), m_pixmapLruList, it->second);
        return;
    }

    if (m_pixmapLruList.size() >= L1_PIXMAP_CACHE_CAPACITY) {
        auto oldest = m_pixmapLruList.back();
        m_pixmapLookup.erase(oldest.first);
        m_pixmapLruList.pop_back();
    }

    m_pixmapLruList.emplace_front(id, pixmap);
    m_pixmapLookup[id] = m_pixmapLruList.begin();
}

std::optional<QPixmap> MapWidget::getPixmapFromL1Cache(const Core::TileId& id) {
    auto it = m_pixmapLookup.find(id);
    if (it == m_pixmapLookup.end()) {
        return std::nullopt;
    }
    m_pixmapLruList.splice(m_pixmapLruList.begin(), m_pixmapLruList, it->second);
    return it->second->second;
}

void MapWidget::notifyViewportChanged() {
    m_lastRequestedBounds = currentTileBounds();
    if (m_tileManager) {
        m_tileManager->updateViewport(m_viewport);
    }
    emit viewportChanged(m_viewport);
}

void MapWidget::clampCenter() {
    const double maxPx = Core::GeoMath::worldSize(m_viewport.zoom);
    m_viewport.centerX = std::clamp(m_viewport.centerX, 0.0, maxPx);
    m_viewport.centerY = std::clamp(m_viewport.centerY, 0.0, maxPx);
}

} // namespace UI
