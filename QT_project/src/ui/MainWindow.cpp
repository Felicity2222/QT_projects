#include "MainWindow.h"
#include "core/GeoMath.h"
#include <QToolBar>
#include <QStatusBar>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QInputDialog>
#include <QDateTime>

namespace UI {

MainWindow::MainWindow(
    std::shared_ptr<Adapters::TileManager> tileManager,
    std::shared_ptr<Adapters::SwitchableTileSource> tileSource,
    std::shared_ptr<UseCases::MarkerSpatialIndex> markerIndex,
    QWidget* parent)
    : QMainWindow(parent)
    , m_tileManager(std::move(tileManager))
    , m_tileSource(std::move(tileSource))
    , m_markerIndex(std::move(markerIndex)) {
    
    setupUi();
    initSampleLandmarks();
}

void MainWindow::setupUi() {
    setWindowTitle("Qt 6 Multithreaded Tile Map - Clean Architecture");
    resize(1240, 840);

    // Central Widget
    auto* centralContainer = new QWidget(this);
    auto* layout = new QVBoxLayout(centralContainer);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_mapWidget = new MapWidget(m_tileManager, m_markerIndex, this);
    layout->addWidget(m_mapWidget);
    setCentralWidget(centralContainer);

    // Toolbar
    auto* toolbar = addToolBar("Map Controls");
    toolbar->setMovable(false);

    auto* btnZoomIn = new QPushButton("+", this);
    btnZoomIn->setToolTip("Zoom In (or Wheel Up)");
    btnZoomIn->setFixedWidth(36);
    toolbar->addWidget(btnZoomIn);
    connect(btnZoomIn, &QPushButton::clicked, m_mapWidget, &MapWidget::zoomIn);

    auto* btnZoomOut = new QPushButton("-", this);
    btnZoomOut->setToolTip("Zoom Out (or Wheel Down)");
    btnZoomOut->setFixedWidth(36);
    toolbar->addWidget(btnZoomOut);
    connect(btnZoomOut, &QPushButton::clicked, m_mapWidget, &MapWidget::zoomOut);

    toolbar->addSeparator();

    auto* btnReset = new QPushButton("Center Map", this);
    toolbar->addWidget(btnReset);
    connect(btnReset, &QPushButton::clicked, m_mapWidget, &MapWidget::resetView);

    auto* btnClearCache = new QPushButton("Purge Caches", this);
    btnClearCache->setToolTip("Purge RAM (L1/L2) and Disk (L3) caches");
    toolbar->addWidget(btnClearCache);
    connect(btnClearCache, &QPushButton::clicked, this, &MainWindow::onClearAllCachesClicked);

    toolbar->addSeparator();

    // Map Format / Source Switcher
    toolbar->addWidget(new QLabel(" Map Format: ", this));
    m_sourceCombo = new QComboBox(this);
    m_sourceCombo->addItem("Procedural Debug (Local Threads)", 0);
    m_sourceCombo->addItem("OpenStreetMap (Disk Cached)", 1);
    m_sourceCombo->addItem("Dark Canvas (Disk Cached)", 2);
    m_sourceCombo->addItem("OpenTopoMap Terrain (Disk Cached)", 3);
    m_sourceCombo->setToolTip("Switch tile provider on the fly with automatic L3 disk caching");
    toolbar->addWidget(m_sourceCombo);
    connect(m_sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSourceModeChanged);

    toolbar->addSeparator();

    // Markers Toggle
    m_markersCheckbox = new QCheckBox("📍 Markers Layer", this);
    m_markersCheckbox->setChecked(true);
    m_markersCheckbox->setToolTip("Toggle vector POI markers (Right-click map to place a pin)");
    toolbar->addWidget(m_markersCheckbox);
    connect(m_markersCheckbox, &QCheckBox::toggled, this, &MainWindow::onMarkersToggled);

    toolbar->addSeparator();

    // Latency simulation control (active in procedural mode)
    m_latencyLabel = new QLabel(" Latency: 30 ms ", this);
    toolbar->addWidget(m_latencyLabel);

    m_latencySlider = new QSlider(Qt::Horizontal, this);
    m_latencySlider->setRange(0, 150);
    m_latencySlider->setValue(30);
    m_latencySlider->setFixedWidth(100);
    m_latencySlider->setToolTip("Simulate background computation delay (ms) for procedural mode");
    toolbar->addWidget(m_latencySlider);
    connect(m_latencySlider, &QSlider::valueChanged, this, &MainWindow::onLatencySliderChanged);

    // Status Bar
    auto* status = statusBar();
    m_zoomLabel = new QLabel("Zoom: 3", this);
    m_coordsLabel = new QLabel("Center: [0.00°, 0.00°]", this);
    m_inFlightLabel = new QLabel("Tasks in flight: 0", this);
    m_ramCacheLabel = new QLabel("L2 RAM: 0", this);
    m_diskCacheLabel = new QLabel("L3 Disk: 0.0 MB", this);
    m_perfLabel = new QLabel("⚡ 60 FPS (1.2 ms)", this);

    status->addPermanentWidget(m_zoomLabel);
    status->addPermanentWidget(m_coordsLabel);
    status->addPermanentWidget(m_inFlightLabel);
    status->addPermanentWidget(m_ramCacheLabel);
    status->addPermanentWidget(m_diskCacheLabel);
    status->addPermanentWidget(m_perfLabel);

    status->showMessage("Left Click + Drag: Pan (inertia) | Wheel: Zoom | Right Click: Place Pin | Click Pin: Info");

    // Connect signals
    connect(m_mapWidget, &MapWidget::viewportChanged, this, &MainWindow::onViewportChanged);
    connect(m_mapWidget, &MapWidget::markerClicked, this, &MainWindow::onMarkerClicked);
    connect(m_mapWidget, &MapWidget::addMarkerRequested, this, &MainWindow::onAddMarkerRequested);
    connect(m_mapWidget, &MapWidget::performanceMetricsUpdated, this, &MainWindow::onPerformanceMetricsUpdated);

    if (m_tileManager) {
        connect(m_tileManager.get(), &Adapters::TileManager::statsChanged,
                this, &MainWindow::onStatsChanged);
    }

    onViewportChanged(m_mapWidget->viewport());
    updateDiskCacheLabel();
}

void MainWindow::initSampleLandmarks() {
    if (!m_markerIndex) return;

    m_markerIndex->addMarker(Core::MapMarker(1, Core::GeoPoint(55.7539, 37.6208), "Moscow (Red Square)", "Capital of Russia", 0xE63946FF));
    m_markerIndex->addMarker(Core::MapMarker(2, Core::GeoPoint(59.9398, 30.3146), "Saint Petersburg (Hermitage)", "Cultural capital", 0x2A9D8FFF));
    m_markerIndex->addMarker(Core::MapMarker(3, Core::GeoPoint(48.8584, 2.2945), "Paris (Eiffel Tower)", "Famous landmark in France", 0xE76F51FF));
    m_markerIndex->addMarker(Core::MapMarker(4, Core::GeoPoint(40.7580, -73.9855), "New York (Times Square)", "Major commercial intersection", 0x457B9DFF));
    m_markerIndex->addMarker(Core::MapMarker(5, Core::GeoPoint(35.6595, 139.7004), "Tokyo (Shibuya Crossing)", "Famous diagonal scramble crossing", 0x9D4EDDFF));

    if (m_mapWidget) {
        m_mapWidget->update();
    }
}

void MainWindow::onViewportChanged(const Core::Viewport& vp) {
    if (m_zoomLabel) {
        m_zoomLabel->setText(QString("Zoom: %1").arg(vp.zoom));
    }

    if (m_coordsLabel) {
        double lat = 0.0;
        double lon = 0.0;
        Core::GeoMath::worldPixelsToLatLon(vp.centerX, vp.centerY, vp.zoom, lat, lon);
        m_coordsLabel->setText(QString("Center: [%1°, %2°]")
                               .arg(lat, 0, 'f', 2)
                               .arg(lon, 0, 'f', 2));
    }
}

void MainWindow::onStatsChanged(int inFlightCount, int cacheSize) {
    if (m_inFlightLabel) {
        m_inFlightLabel->setText(QString("Tasks in flight: %1").arg(inFlightCount));
    }
    if (m_ramCacheLabel) {
        m_ramCacheLabel->setText(QString("L2 RAM: %1").arg(cacheSize));
    }
    updateDiskCacheLabel();
}

void MainWindow::updateDiskCacheLabel() {
    if (!m_diskCacheLabel || !m_tileSource || !m_tileSource->diskCache()) {
        return;
    }
    double mb = static_cast<double>(m_tileSource->diskCache()->currentDiskUsageBytes()) / (1024.0 * 1024.0);
    m_diskCacheLabel->setText(QString("L3 Disk: %1 MB").arg(mb, 0, 'f', 1));
}

void MainWindow::onPerformanceMetricsUpdated(double renderTimeMs, double fps) {
    if (m_perfLabel) {
        m_perfLabel->setText(QString("⚡ %1 FPS (%2 ms)")
                             .arg(fps, 0, 'f', 0)
                             .arg(renderTimeMs, 0, 'f', 1));
    }
}

void MainWindow::onLatencySliderChanged(int value) {
    if (m_tileSource && m_tileSource->proceduralSource()) {
        m_tileSource->proceduralSource()->setSimulatedLatencyMs(value);
    }
    if (m_latencyLabel) {
        m_latencyLabel->setText(QString(" Latency: %1 ms ").arg(value));
    }
}

void MainWindow::onSourceModeChanged(int index) {
    if (!m_tileSource) return;

    auto mode = static_cast<Adapters::SwitchableTileSource::SourceMode>(index);
    m_tileSource->setMode(mode);

    if (mode == Adapters::SwitchableTileSource::SourceMode::Procedural) {
        m_latencySlider->setEnabled(true);
        if (m_tileSource->proceduralSource()) {
            m_latencyLabel->setText(QString(" Latency: %1 ms ")
                                    .arg(m_tileSource->proceduralSource()->simulatedLatencyMs()));
        }
    } else {
        m_latencySlider->setEnabled(false);
        m_latencyLabel->setText(" Latency: Network / Disk ");
    }

    if (m_mapWidget) {
        m_mapWidget->clearLocalCache();
    }
    updateDiskCacheLabel();
}

void MainWindow::onClearAllCachesClicked() {
    if (m_mapWidget) {
        m_mapWidget->clearLocalCache();
    }
    if (m_tileSource) {
        m_tileSource->clearDiskCache();
    }
    updateDiskCacheLabel();
}

void MainWindow::onMarkersToggled(bool checked) {
    if (m_mapWidget) {
        m_mapWidget->setMarkersVisible(checked);
    }
}

void MainWindow::onMarkerClicked(const Core::MapMarker& marker) {
    statusBar()->showMessage(QString("📍 Selected Pin: %1 [%2°, %3°] - %4")
                             .arg(QString::fromStdString(marker.title))
                             .arg(marker.position.lat, 0, 'f', 4)
                             .arg(marker.position.lon, 0, 'f', 4)
                             .arg(QString::fromStdString(marker.description)), 5000);
}

void MainWindow::onAddMarkerRequested(double lat, double lon) {
    bool ok = false;
    QString prompt = QString("Enter title for marker at [%1°, %2°]:")
                     .arg(lat, 0, 'f', 4)
                     .arg(lon, 0, 'f', 4);

    QString title = QInputDialog::getText(this, "Add Map Marker", prompt, QLineEdit::Normal, "My Landmark", &ok);
    if (ok && !title.trimmed().isEmpty()) {
        if (m_markerIndex) {
            int64_t id = static_cast<int64_t>(QDateTime::currentMSecsSinceEpoch());
            m_markerIndex->addMarker(Core::MapMarker(id, Core::GeoPoint(lat, lon), title.trimmed().toStdString(), "User-added marker", 0x3A86FFFF));
            if (m_mapWidget) {
                m_mapWidget->update();
            }
            statusBar()->showMessage(QString("📍 Added marker '%1' at [%2°, %3°]")
                                     .arg(title.trimmed())
                                     .arg(lat, 0, 'f', 4)
                                     .arg(lon, 0, 'f', 4), 4000);
        }
    }
}

} // namespace UI
