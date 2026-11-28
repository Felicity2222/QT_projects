# Руководство по тестированию (Unit Testing)

Данный документ описывает структуру, сценарии и методику модульного тестирования в проекте.

---

## 1. Стратегия тестирования Чистой архитектуры

Одно из главных преимуществ следования Чистой архитектуре Роберта Мартина — **возможность полного автоматизированного тестирования бизнес-логики без запуска графического интерфейса**.

- **Без GUI-потока**: тесты выполняются как консольное приложение без необходимости создания окон, графических контекстов и симуляции кликов мыши.
- **Детерминированность**: использование синхронного исполнителя `SyncTaskRunner` исключает случайные гонки данных и флакующие (нестабильные) тесты.
- **Изолированность**: каждый модуль проверяется независимо через Mock-объекты интерфейсов (`ITileSource`, `ITileCache`, `ITaskRunner`, `ICancellationToken`).

---

## 2. Описание тестовых наборов

Тестовый исполняемый файл `TileMapTests.exe` объединяет 9 тестовых наборов:

```mermaid
flowchart LR
    Tests["TileMapTests"] --> Geo["TestGeoMath"]
    Tests --> Calc["TestCalculateVisibleTiles"]
    Tests --> Cache["TestLRUCache"]
    Tests --> InFlight["TestInFlightTracker"]
    Tests --> Pipeline["TestTilePipelineCoordinator"]
    Tests --> Switch["TestSwitchableTileSource"]
    Tests --> Disk["TestDiskTileCache"]
    Tests --> Kin["TestKinematicsAndFallback"]
    Tests --> Marker["TestMarkerSpatialIndex"]
```

### 2.1. `TestGeoMath` (`tests/TestGeoMath.h`)
- `testWorldSize()`: проверяет экспоненциальный рост размера мира по формуле $256 \times 2^z$ для уровней масштабирования 0, 1, 2, 10.
- `testLatLonRoundtrip()`: проверяет точность проекции Web Mercator. Географические координаты Москвы ($55.7558^{\circ}$ с.ш., $37.6173^{\circ}$ в.д.) проецируются в мировые пиксели и преобразуются обратно. Ошибка не должна превышать $0.0001^{\circ}$.
- `testClampCoords()`: проверяет ограничение координат тайлов при выходе за пределы допустимого диапазона $[0, 2^z - 1]$.

### 2.2. `TestCalculateVisibleTiles` (`tests/TestCalculateVisibleTiles.h`)
- `testCenterFirstOrdering()`:
  - Формирует видовой экран, центрированный ровно на тайле $(3, 4, 4)$.
  - Проверяет, что тайл $(3, 4, 4)$ оказывается строго **первым** в списке видимых тайлов.
  - Проверяет инвариант монотонного неубывания расстояния от центра для каждого последующего тайла в списке (Center-First сортировка).
- `testInvalidViewportReturnsEmpty()`: проверяет устойчивость алгоритма при передаче некорректных параметров (отрицательный зум, нулевая ширина или высота окна).

### 2.3. `TestLRUCache` (`tests/TestLRUCache.h`)
- `testBasicPutAndGet()`: базовые операции добавления, чтения и проверки наличия по ключу `TileId`.
- `testLruEvictionPolicy()`:
  - Инициализируется кэш емкостью 3 элемента.
  - Добавляются тайлы 1, 2, 3.
  - Выполняется чтение тайла 1 (он становится Most Recently Used).
  - Добавляется тайл 4.
  - Проверяется, что наименее востребованный тайл 2 был вытеснен, а тайлы 1, 3 и 4 остались в кэше.
- `testConcurrentAccess()`:
  - Многопоточный стресс-тест. Запускаются 4 параллельных потока ОС, каждый из которых выполняет сотни чередующихся операций чтения и записи.

### 2.4. `TestInFlightTracker` (`tests/TestInFlightTracker.h`)
- `testBasicDeduplication()`:
  - Проверяет, что первый вызов `tryAcquire(tile)` возвращает `true`.
  - Повторный вызов `tryAcquire(tile)` для того же тайла возвращает `false` (предотвращение задвоения фоновых задач).
  - После вызова `release(tile)` повторный захват снова возвращает `true`.
- `testConcurrentRaceForSameTile()`:
  - 8 независимых потоков одновременно пытаются вызвать `tryAcquire` для одного и того же `TileId`.
  - Атомарно ровно один поток получает `true`, а остальные 7 потоков получают `false`.

### 2.5. `TestTilePipelineCoordinator` (`tests/TestTilePipelineCoordinator.h`)
- `testCacheHitAvoidsSourceFetch()`:
  - Выполняется первый запрос тайла. Проверяется, что произошел вызов `fetchTile()` у источника и результат сохранился в кэш.
  - Выполняется второй запрос того же тайла. Проверяется, что счетчик вызовов источника остался равен 1.
- `testCancellationAbortsExecution()`:
  - Создается токен отмены, который отменяется до диспетчеризации задачи.
  - Проверяется, что задача была моментально прервана, источник не вызывался, коллбек не сработал.

### 2.6. `TestSwitchableTileSource` (`tests/TestSwitchableTileSource.h`)
- `testDynamicSwitching()`:
  - Проверяет вызов первого источника при активном режиме `Procedural`.
  - Переключает режим на `OpenStreetMap` на лету и проверяет, что последующие вызовы `fetchTile()` обращаются ко второму источнику.
- `testConcurrentFetchDuringSwitch()`:
  - Многопоточный стресс-тест (4 потока), одновременно выполняющих запросы тайлов и переключающих режим источника в реальном времени.

### 2.7. `TestDiskTileCache` (`tests/TestDiskTileCache.h`)
- `testDiskPutAndGet()`:
  - Запись тайла в тестовую изолированную директорию на диске в формате PNG.
  - Проверка корректности считывания и валидности растровых данных RGBA.
- `testCachedTileSourceDecoratorHit()`:
  - Проверка работы декоратора: при первом запросе тайл запрашивается из источника и сохраняется на диск.
  - При повторном запросе тайл считывается с диска без сетевых обращений.
- `testDiskClear()`:
  - Проверка полной очистки каталога кэша и сброса счетчика занятого места до 0.

### 2.8. `TestKinematicsAndFallback` (`tests/TestKinematicsAndFallback.h`)
- `testInertiaVelocityDecay()`:
  - Проверка математической модели экспоненциального затухания скорости инерции скольжения ($v_{t+1} = v_t \times 0.92$) до порога остановки $< 0.015$ px/ms.
- `testBidirectionalFallbackTileCoordinates()`:
  - Проверка точного геометрического соответствия координат родительского квадранта (Over-zoom) и 4 дочерних тайлов (Under-zoom).

### 2.9. `TestMarkerSpatialIndex` (`tests/TestMarkerSpatialIndex.h`)
- `testAddAndRemove()`:
  - Добавление маркеров, удаление по ID, проверка размера индекса.
- `testFindVisibleMarkers()`:
  - Проверка пространственной выборки: маркер, попадающий в видимый видовой экран, возвращается; маркер за пределами экрана отсекается.
- `testFindMarkerAtHitTest()`:
  - Проверка близости координат: клик в радиусе 15 px регистрирует попадание; клик в 80 px возвращает промах.

---

## 3. Инструкция по сборке и запуску тестов

### Через CTest (рекомендуемый способ):
```powershell
$env:PATH = "C:\Qt\6.12.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:PATH"
cd build
ctest --output-on-failure
```

### Прямой запуск исполняемого файла:
```powershell
.\build\tests\TileMapTests.exe
```

Вывод программы отобразит статус прохождения всех 9 тестовых наборов:
```
********* Start testing of TestGeoMath *********
Totals: 5 passed, 0 failed
********* Start testing of TestCalculateVisibleTiles *********
Totals: 3 passed, 0 failed
********* Start testing of TestLRUCache *********
Totals: 5 passed, 0 failed
********* Start testing of TestInFlightTracker *********
Totals: 4 passed, 0 failed
********* Start testing of TestTilePipelineCoordinator *********
Totals: 4 passed, 0 failed
********* Start testing of TestSwitchableTileSource *********
Totals: 4 passed, 0 failed
********* Start testing of TestDiskTileCache *********
Totals: 5 passed, 0 failed
********* Start testing of TestKinematicsAndFallback *********
Totals: 4 passed, 0 failed
********* Start testing of TestMarkerSpatialIndex *********
Totals: 3 passed, 0 failed
```
