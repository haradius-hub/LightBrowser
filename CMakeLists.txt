cmake_minimum_required(VERSION 3.21)

project(LightBrowser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets WebEngineCore WebEngineWidgets Test LinguistTools)

qt_add_executable(LightBrowser
    src/main.cpp
    src/core/AbstractWebView.h
    src/core/AdBlockFilterList.h
    src/core/AdBlockFilterList.cpp
    src/core/AdBlockRequestInterceptor.h
    src/core/AdBlockRequestInterceptor.cpp
    src/core/ExtensionManifestValidator.h
    src/core/ExtensionManifestValidator.cpp
    src/core/ExtensionLoader.h
    src/core/ExtensionLoader.cpp
    src/core/ExtensionPackageManagers.h
    src/core/ExtensionPackageManagers.cpp
    src/core/ExtensionManagerService.h
    src/core/ExtensionManagerService.cpp
    src/core/SyncProvider.h
    src/core/RenderFactory.h
    src/core/RenderFactory.cpp
    src/render/qtwebengine/QtWebEngineView.h
    src/render/qtwebengine/QtWebEngineView.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/ExtensionManagerDialog.h
    src/ui/ExtensionManagerDialog.cpp
)

target_link_libraries(LightBrowser PRIVATE Qt6::Widgets Qt6::WebEngineCore Qt6::WebEngineWidgets)

qt_add_translations(LightBrowser
    TS_FILES extensions/language/czelang/lightbrowser_cs_CZ.ts
    RESOURCE_PREFIX "/i18n"
)

if(MSVC)
    target_compile_options(LightBrowser PRIVATE /W4 /permissive-)
else()
    target_compile_options(LightBrowser PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS LightBrowser RUNTIME DESTINATION bin BUNDLE DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    qt_add_executable(ExtensionManifestValidatorTest
        tests/ExtensionManifestValidatorTest.cpp
        src/core/AdBlockFilterList.h
        src/core/AdBlockFilterList.cpp
        src/core/AdBlockRequestInterceptor.h
        src/core/AdBlockRequestInterceptor.cpp
        src/core/ExtensionManifestValidator.h
        src/core/ExtensionManifestValidator.cpp
        src/core/ExtensionLoader.h
        src/core/ExtensionLoader.cpp
        src/core/ExtensionPackageManagers.h
        src/core/ExtensionPackageManagers.cpp
        src/core/ExtensionManagerService.h
        src/core/ExtensionManagerService.cpp
    )
    set_target_properties(ExtensionManifestValidatorTest PROPERTIES WIN32_EXECUTABLE FALSE)
    target_link_libraries(ExtensionManifestValidatorTest PRIVATE Qt6::Core Qt6::WebEngineCore Qt6::Test)
    add_test(NAME ExtensionManifestValidatorTest COMMAND ExtensionManifestValidatorTest)
endif()
