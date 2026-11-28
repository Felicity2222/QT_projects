#include "LocalProceduralTileSource.h"
#include <QImage>
#include <QPainter>
#include <QFont>
#include <QPen>
#include <QBrush>
#include <QColor>
#include <thread>
#include <chrono>

namespace Adapters {

LocalProceduralTileSource::LocalProceduralTileSource(int simulatedLatencyMs)
    : m_latencyMs(simulatedLatencyMs) {
}

std::optional<Core::TileData> LocalProceduralTileSource::fetchTile(
    const Core::TileId& id,
    const UseCases::ICancellationToken& token) {

    const int totalLatency = m_latencyMs.load(std::memory_order_relaxed);
    if (totalLatency > 0) {
        const int stepMs = 5;
        int elapsed = 0;
        while (elapsed < totalLatency) {
            if (token.isCancelled()) {
                return std::nullopt;
            }
            const int sleepChunk = std::min(stepMs, totalLatency - elapsed);
            std::this_thread::sleep_for(std::chrono::milliseconds(sleepChunk));
            elapsed += sleepChunk;
        }
    }

    if (token.isCancelled()) {
        return std::nullopt;
    }

    constexpr int size = Core::TileData::DEFAULT_SIZE;
    QImage img(size, size, QImage::Format_RGBA8888);

    int hue = (id.zoom * 28) % 360;

    bool isFeature = ((id.x * 7 + id.y * 13) % 5 == 0);
    QColor bgColor;
    if (isFeature) {
        bgColor = QColor::fromHsl(hue, 80, 210);
    } else {
        bgColor = QColor::fromHsl((hue + 40) % 360, 60, 235);
    }
    img.fill(bgColor);

    {
        QPainter painter(&img);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        QPen borderPen(QColor(60, 70, 90, 180));
        borderPen.setWidth(2);
        painter.setPen(borderPen);
        painter.drawRect(1, 1, size - 2, size - 2);

        QPen gridPen(QColor(100, 110, 130, 60));
        gridPen.setStyle(Qt::DashLine);
        painter.setPen(gridPen);
        painter.drawLine(size / 2, 0, size / 2, size);
        painter.drawLine(0, size / 2, size, size / 2);

        painter.setPen(QPen(QColor(70, 90, 120, 80), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPoint(size / 2, size / 2), 48, 48);

        QFont titleFont("Segoe UI", 12, QFont::Bold);
        painter.setFont(titleFont);
        painter.setPen(QColor(20, 30, 50));

        QString zoomStr = QString("ZOOM %1").arg(id.zoom);
        painter.drawText(QRect(0, 30, size, 24), Qt::AlignCenter, zoomStr);

        QFont coordFont("Consolas", 14, QFont::Bold);
        painter.setFont(coordFont);
        painter.setPen(QColor(30, 45, 75));
        QString coordsStr = QString("[%1, %2]").arg(id.x).arg(id.y);
        painter.drawText(QRect(0, size / 2 - 12, size, 24), Qt::AlignCenter, coordsStr);

        QFont subFont("Segoe UI", 9, QFont::Normal);
        painter.setFont(subFont);
        painter.setPen(QColor(90, 100, 120));
        painter.drawText(QRect(0, size - 45, size, 20), Qt::AlignCenter, "Tile 256x256 RGBA");
    }

    if (token.isCancelled()) {
        return std::nullopt;
    }

    const size_t byteCount = static_cast<size_t>(img.sizeInBytes());
    const uint8_t* rawBits = img.constBits();
    std::vector<uint8_t> pixelBuffer(rawBits, rawBits + byteCount);

    return Core::TileData(size, size, std::move(pixelBuffer));
}

}
