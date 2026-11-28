# Спецификация API и Потокобезопасность

Данный документ содержит спецификацию контрактов публичных интерфейсов, используемых в проекте, а также матрицу потокобезопасности (Thread Safety Matrix).

---

## 1. Матрица потокобезопасности (Thread Safety Matrix)

| Класс / Компонент | Слой | Потокобезопасность | Примечание |
| :--- | :--- | :--- | :--- |
| **`Core::TileId`** | Entities | **Thread-safe** | Неизменяемый (Immutable) объект-значение. |
| **`Core::TileData`** | Entities | **Reentrant** | Объект-значение с поддержкой перемещения (Move Semantics). |
| **`Core::Viewport`** | Entities | **Reentrant** | Структура параметров камеры. |
| **`Core::GeoPoint`** | Entities | **Thread-safe** | Неизменяемая географическая точка WGS84. |
| **`Core::MapMarker`** | Entities | **Reentrant** | Объект-значение векторной метки POI. |
| **`Core::GeoMath`** | Entities | **Thread-safe** | Набор чистых статических функций без внутреннего состояния. |
| **`UseCases::MarkerSpatialIndex`** | Use Cases | **Thread-safe** | Пространственный индекс маркеров (std::mutex). |
| **`UseCases::ICancellationToken`** | Use Cases | **Thread-safe** | Методы `isCancelled` и `cancel` вызываются из любых потоков. |
| **`UseCases::CancellationToken`** | Use Cases | **Thread-safe** | Реализация на `std::atomic<bool>`. Lock-free. |
| **`UseCases::ITileSource`** | Use Cases | **Thread-safe** | `fetchTile` вызывается параллельно из пула потоков. |
| **`UseCases::ITileCache`** | Use Cases | **Thread-safe** | Все операции чтения и записи защищены мьютексом. |
| **`UseCases::LRUCache`** | Use Cases | **Thread-safe** | Потокобезопасная реализация на `std::mutex`. |
| **`UseCases::InFlightTracker`** | Use Cases | **Thread-safe** | Атомарный захват и освобождение задач под мьютексом. |
| **`UseCases::CalculateVisibleTilesUseCase`** | Use Cases | **Thread-safe / Reentrant** | Чистый сценарий без разделяемого состояния. |
| **`UseCases::TilePipelineCoordinator`** | Use Cases | **Thread-safe** | Оркестратор запросов. Все методы потокобезопасны. |
| **`Adapters::QtTaskRunner`** | Adapters | **Thread-safe** | `postTask` и `cancelAllPending` потокобезопасны. |
| **`Adapters::LocalProceduralTileSource`** | Adapters | **Thread-safe** | Безопасная генерация независимых тайлов через QPainter/QImage. |
| **`Adapters::NetworkTileSource`** | Adapters | **Thread-safe** | Сетевая загрузка через QNetworkAccessManager в рабочем потоке. |
| **`Adapters::DiskTileCache`** | Adapters | **Thread-safe** | Атомарная запись PNG и чтение файлов с защитой мьютексом. |
| **`Adapters::CachedTileSource`** | Adapters | **Thread-safe** | Декоратор ITileSource с прозрачным L3 дисковым кэшированием. |
| **`Adapters::SwitchableTileSource`** | Adapters | **Thread-safe** | Потокобезопасное переключение активного источника тайлов на лету. |
| **`Adapters::TileManager`** | Adapters | **Main GUI Thread Only** | Связан с циклом событий Qt. Публичные методы вызываются из GUI. |
| **`UI::MapWidget`** | Frameworks | **Main GUI Thread Only** | Наследник `QWidget`. Отрисовка тайлов и векторных меток. |
| **`UI::MainWindow`** | Frameworks | **Main GUI Thread Only** | Главное окно приложения с переключателем форматов и слоев. |

---

## 2. Спецификация пространственного индекса маркеров

### 2.1. `MarkerSpatialIndex`
```cpp
class MarkerSpatialIndex {
public:
    void addMarker(Core::MapMarker marker);
    bool removeMarker(int64_t id);
    void clear();
    size_t size() const;
    std::vector<Core::MapMarker> findVisibleMarkers(const Core::Viewport& viewport) const;
    std::optional<Core::MapMarker> findMarkerAt(double worldX, double worldY, double radiusPixels, int zoom) const;
};
```
- **Контракт**:
  - `addMarker(marker)`: добавляет маркер по ID. Если маркер с таким ID уже существовал, замещает его.
  - `findVisibleMarkers(viewport)`: возвращает вектор всех маркеров, географические координаты которых при текущем масштабе `viewport.zoom` попадают в видимый экран с учетом запаса на отрисовку булавки.
  - `findMarkerAt(...)`: выполняет хит-тестинг точки клика или наведения курсора мыши. Возвращает ближайший маркер в радиусе `radiusPixels` пикселей.
  - **Потокобезопасность**: Все методы защищены внутренним `std::mutex`.
