# Архитектура проекта: Чистая архитектура Роберта Мартина

Данный документ описывает архитектурную модель картографического приложения, спроектированную по канонам **Чистой архитектуры (Clean Architecture)** Роберта Мартина («Дядюшки Боба»), принципам **SOLID** и паттернам изоляции фреймворка.

---

## 1. Введение и философия дизайна

Главная цель архитектуры — **отделить бизнес-логику работы с тайлами и карту от конкретного пользовательского интерфейса (Qt Widgets), файловой системы, сетевого стека и механизма исполнения фоновых потоков (Qt Threads)**.

### Преимущества такого подхода:
1. **Тестируемость**: вся бизнес-логика (расчет видимых тайлов, вытеснение кэша, приоритизация, отмена устаревших задач, дедупликация, пространственный поиск маркеров) тестируется на 100% без запуска оконной системы, создания виджетов и цикла событий Qt.
2. **Независимость от фреймворка**: UI на QtWidgets можно заменить на Qt Quick (QML), ImGui, SDL2 или даже консольный рендерер без изменения бизнес-логики.
3. **Паттерн Strategy и Decorator для форматов карт**:
   - `SwitchableTileSource` (Strategy) управляет активным источником карты на лету.
   - `CachedTileSource` (Decorator) прозрачно оборачивает сетевые запросы персистентным дисковым кэшем (`DiskTileCache`).
4. **Интерактивный векторный слой**: сущности `GeoPoint` и `MapMarker` изолированы в слое Entities, а пространственный поиск `MarkerSpatialIndex` вынесен в Use Cases, что позволяет использовать его с любым рендерером.

---

## 2. Разделение на 4 слоя и диаграмма зависимостей

Система организована в виде четырех концентрических слоев:

```mermaid
flowchart TD
    subgraph Layer4 ["4. Frameworks & Drivers (Внешний слой)"]
        UI["MapWidget (Custom QWidget), MainWindow"]
        QtThreads["QtThreadPool, QRunnable, QEventLoop"]
        QtNetwork["QNetworkAccessManager, QNetworkReply"]
        Filesystem["Local Disk Storage (QFile / QDir)"]
    end

    subgraph Layer3 ["3. Interface Adapters"]
        Presenter["MapPresenter / TileManager"]
        QtRunner["QtTaskRunner (implements ITaskRunner)"]
        SwitchSource["SwitchableTileSource (implements ITileSource)"]
        CachedSource["CachedTileSource (Decorator ITileSource)"]
        DiskCache["DiskTileCache (L3 Disk Cache)"]
        ProcSource["LocalProceduralTileSource (implements ITileSource)"]
        NetSource["NetworkTileSource (implements ITileSource)"]
    end

    subgraph Layer2 ["2. Use Cases (Бизнес-правила приложения)"]
        CalcVisible["CalculateVisibleTilesUseCase"]
        Pipeline["TilePipelineCoordinator"]
        LRUPolicy["LRUCache (implements ITileCache)"]
        InFlight["InFlightTracker"]
        Spatial["MarkerSpatialIndex (Spatial Query & Hit Test)"]
        Interfaces["Interfaces: ITileSource, ITileCache, ITaskRunner, ICancellationToken"]
    end

    subgraph Layer1 ["1. Entities (Ядро предметной области)"]
        TileId["TileId (z, x, y, hash)"]
        TileData["TileData (raw RGBA bytes, dimensions)"]
        Viewport["Viewport (center, zoom, window size)"]
        GeoPoint["GeoPoint (latitude, longitude)"]
        MapMarker["MapMarker (id, GeoPoint, title, description)"]
        GeoMath["GeoMath (Web Mercator EPSG:3857)"]
    end

    UI --> Presenter
    UI --> Spatial
    QtThreads --> QtRunner
    QtNetwork --> NetSource
    Filesystem --> DiskCache
    Presenter --> Pipeline
    Presenter --> CalcVisible
    QtRunner -.->|implements| Interfaces
    SwitchSource -.->|implements| Interfaces
    SwitchSource --> ProcSource
    SwitchSource --> CachedSource
    CachedSource -.->|implements| Interfaces
    CachedSource --> DiskCache
    CachedSource --> NetSource
    ProcSource -.->|implements| Interfaces
    NetSource -.->|implements| Interfaces
    Pipeline --> Interfaces
    Pipeline --> LRUPolicy
    Pipeline --> InFlight
    Spatial --> MapMarker
    Spatial --> Viewport
    Spatial --> GeoMath
    CalcVisible --> Viewport
    CalcVisible --> TileId
    LRUPolicy --> TileId
    LRUPolicy --> TileData
    GeoMath --> TileId
    GeoMath --> Viewport
```

---

## 3. Спецификация слоя Entities и Use Cases для векторных маркеров

1. **`Core::GeoPoint`** (`src/core/GeoPoint.h`):
   - Чистая WGS84 координата (широта, долгота) с математической валидацией диапазона проекции Mercator ($[-85.0511^{\circ}, +85.0511^{\circ}]$).
2. **`Core::MapMarker`** (`src/core/MapMarker.h`):
   - Идентификатор метки, географическое положение `GeoPoint`, заголовок, описание и RGBA-цвет.
3. **`UseCases::MarkerSpatialIndex`** (`src/usecases/MarkerSpatialIndex.h`):
   - Потокобезопасное хранилище и пространственный индекс.
   - `findVisibleMarkers(viewport)`: фильтрует только маркеры, пересекающие текущее поле обзора экрана с учетом визуального запаса иконок.
   - `findMarkerAt(wx, wy, radius, zoom)`: вычисляет евклидово расстояние в экранных пикселях для точного выбора метки при клике и наведении мыши.

---

## 4. Точка сборки (Composition Root) и Dependency Injection

Сборка графа объектов происходит в единственном месте — `src/ui/main.cpp`:

```cpp
// 1. Создание адаптеров и инфраструктурных компонентов
auto tileSource = std::make_shared<Adapters::SwitchableTileSource>();
auto tileCache = std::make_shared<UseCases::LRUCache>(512);           // L2 RAM кэш
auto taskRunner = std::make_shared<Adapters::QtTaskRunner>();         // QThreadPool исполнитель
auto inFlightTracker = std::make_shared<UseCases::InFlightTracker>(); // Дедупликация задач

// 2. Внедрение зависимостей в Use Case координатор
auto coordinator = std::make_shared<UseCases::TilePipelineCoordinator>(
    tileSource,
    tileCache,
    taskRunner,
    inFlightTracker);

// 3. Создание пространственного индекса маркеров
auto markerIndex = std::make_shared<UseCases::MarkerSpatialIndex>();

// 4. Создание адаптера интерфейса
auto tileManager = std::make_shared<Adapters::TileManager>(coordinator);

// 5. Запуск UI слоя
UI::MainWindow mainWindow(tileManager, tileSource, markerIndex);
mainWindow.show();
```
