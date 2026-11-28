cmake_minimum_required(VERSION 3.16)

project(RayTracingHouse LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Включаем максимальную оптимизацию компилятора для быстрой трассировки лучей
if(MSVC)
    add_compile_options(/O2)
    add_compile_definitions(_USE_MATH_DEFINES)
else()
    add_compile_options(-O3)
endif()

# Автоматический поиск Qt 6 или Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Concurrent)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Concurrent)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_executable(RayTracingHouse
    main.cpp
)

target_link_libraries(RayTracingHouse PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Concurrent
)

# Скрываем консольное окно при запуске на Windows
if(WIN32)
    set_target_properties(RayTracingHouse PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
