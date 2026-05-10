cmake_minimum_required(VERSION 3.21)

project(CGen VERSION 2.0.0 LANGUAGES CXX)

# C++17 is enough for this app and works well with Qt 6.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lets Qt generate the code it needs for signals and slots.
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# Only these OpenCV modules are used by CGen.
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)

qt_add_executable(CGen
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/PaletteExtractor.h
    src/PaletteExtractor.cpp
    src/ColorResult.h
)

target_include_directories(CGen PRIVATE
    src
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(CGen PRIVATE
    Qt6::Core
    Qt6::Widgets
    ${OpenCV_LIBS}
)

# Build a normal .app bundle on macOS.
if(APPLE)
    set_target_properties(CGen PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "CGen"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.cgen.palette"
    )
endif()
