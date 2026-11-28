cmake_minimum_required(VERSION 3.16)

project(PolygonOps LANGUAGES CXX)

# Устанавливаем стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем Qt 6 или Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Автоматическая генерация MOC файлов (нужно для сигналов/слотов)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Создаем исполняемый файл из одного файла main.cpp
add_executable(PolygonOps main.cpp)

# Линкуем библиотеку Widgets
target_link_libraries(PolygonOps PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
