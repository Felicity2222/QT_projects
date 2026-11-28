#pragma once

#include <QMainWindow>
#include <QLabel>
#include <QSlider>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <memory>
#include "adapters/TileManager.h"
#include "adapters/SwitchableTileSource.h"
#include "usecases/MarkerSpatialIndex.h"
#include "MapWidget.h"

namespace UI {

/**
 * @brief Main application window providing UI controls, 3-level cache statistics,
 * format switcher, vector marker management, live FPS diagnostics,
 * and embedding the interactive MapWidget canvas.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(
        std::shared_ptr<Adapters::TileManager> tileManager,
        std::shared_ptr<Adapters::SwitchableTileSource> tileSource,
        std::shared_ptr<UseCases::MarkerSpatialIndex> markerIndex,
        QWidget* parent = nullptr);

    ~MainWindow() override = default;

private slots:
    void onViewportChanged(const Core::Viewport& vp);
    void onStatsChanged(int inFlightCount, int cacheSize);
    void onLatencySliderChanged(int value);
    void onSourceModeChanged(int index);
    void onClearAllCachesClicked();
    void onMarkersToggled(bool checked);
    void onMarkerClicked(const Core::MapMarker& marker);
    void onAddMarkerRequested(double lat, double lon);
    void onPerformanceMetricsUpdated(double renderTimeMs, double fps);

private:
    std::shared_ptr<Adapters::TileManager> m_tileManager;
    std::shared_ptr<Adapters::SwitchableTileSource> m_tileSource;
    std::shared_ptr<UseCases::MarkerSpatialIndex> m_markerIndex;

    MapWidget* m_mapWidget = nullptr;

    // Toolbar controls
    QComboBox* m_sourceCombo = nullptr;
    QCheckBox* m_markersCheckbox = nullptr;
    QLabel* m_latencyLabel = nullptr;
    QSlider* m_latencySlider = nullptr;

    // Status bar labels
    QLabel* m_zoomLabel = nullptr;
    QLabel* m_coordsLabel = nullptr;
    QLabel* m_inFlightLabel = nullptr;
    QLabel* m_ramCacheLabel = nullptr;
    QLabel* m_diskCacheLabel = nullptr;
    QLabel* m_perfLabel = nullptr;

    void setupUi();
    void updateDiskCacheLabel();
    void initSampleLandmarks();
};

} // namespace UI
