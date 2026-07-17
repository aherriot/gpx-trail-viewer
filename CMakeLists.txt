cmake_minimum_required(VERSION 3.16)
project(qt-tracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test Quick QuickWidgets Positioning Location Charts)

add_library(gpx STATIC
    src/gpx/GpxPoint.h
    src/gpx/GpxParser.h
    src/gpx/GpxParser.cpp
    src/gpx/Geo.h
    src/gpx/Geo.cpp
)
target_include_directories(gpx PUBLIC src/gpx)
target_link_libraries(gpx PUBLIC Qt6::Core)

qt_add_resources(QT_TRACKER_QRC_SOURCES resources/qml.qrc)

add_executable(qt-tracker
    main.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/TrailTableModel.h
    src/ui/TrailTableModel.cpp
    src/ui/MapView.h
    src/ui/MapView.cpp
    src/ui/ElevationChart.h
    src/ui/ElevationChart.cpp
    ${QT_TRACKER_QRC_SOURCES}
)
target_include_directories(qt-tracker PRIVATE src/ui)
target_link_libraries(qt-tracker PRIVATE
    Qt6::Widgets
    Qt6::Quick
    Qt6::QuickWidgets
    Qt6::Positioning
    Qt6::Location
    Qt6::Charts
    gpx
)

enable_testing()
add_subdirectory(tests)
