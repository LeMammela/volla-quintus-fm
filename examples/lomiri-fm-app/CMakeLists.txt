cmake_minimum_required(VERSION 3.16)
project(fmradio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Svg DBus)

add_executable(fmradio
    src/main.cpp
    src/qml/ui.qrc
    data/icons/icons.qrc
)

target_link_libraries(fmradio PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::QuickControls2
    Qt5::Svg
    Qt5::DBus
)
