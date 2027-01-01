cmake_minimum_required(VERSION 3.21)

project(LightBrowser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets WebEngineWidgets)

qt_add_executable(LightBrowser
    src/main.cpp
    src/core/AbstractWebView.h
    src/core/ExtensionManifestValidator.h
    src/core/ExtensionManifestValidator.cpp
    src/core/RenderFactory.h
    src/core/RenderFactory.cpp
    src/render/qtwebengine/QtWebEngineView.h
    src/render/qtwebengine/QtWebEngineView.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

target_link_libraries(LightBrowser PRIVATE Qt6::Widgets Qt6::WebEngineWidgets)

if(MSVC)
    target_compile_options(LightBrowser PRIVATE /W4 /permissive-)
else()
    target_compile_options(LightBrowser PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS LightBrowser RUNTIME DESTINATION bin BUNDLE DESTINATION .)
