#include <QApplication>
#include <memory>
#include "adapters/SwitchableTileSource.h"
#include "adapters/QtTaskRunner.h"
#include "adapters/TileManager.h"
#include "usecases/LRUCache.h"
#include "usecases/InFlightTracker.h"
#include "usecases/TilePipelineCoordinator.h"
#include "usecases/MarkerSpatialIndex.h"
#include "ui/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("QtTileMap");
    app.setOrganizationName("EduCleanArch");

    auto tileSource = std::make_shared<Adapters::SwitchableTileSource>();
    auto tileCache = std::make_shared<UseCases::LRUCache>(512);
    auto taskRunner = std::make_shared<Adapters::QtTaskRunner>();
    auto inFlightTracker = std::make_shared<UseCases::InFlightTracker>();

    auto coordinator = std::make_shared<UseCases::TilePipelineCoordinator>(
        tileSource,
        tileCache,
        taskRunner,
        inFlightTracker);

    auto markerIndex = std::make_shared<UseCases::MarkerSpatialIndex>();

    auto tileManager = std::make_shared<Adapters::TileManager>(coordinator);

    UI::MainWindow mainWindow(tileManager, tileSource, markerIndex);
    mainWindow.show();

    return app.exec();
}
