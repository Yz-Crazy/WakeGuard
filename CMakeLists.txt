cmake_minimum_required(VERSION 3.16)
project(WakeGuard LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

option(WAKEGUARD_STATIC "Require static Qt and link the MSVC runtime statically" OFF)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

if (WAKEGUARD_STATIC)
    get_target_property(qt_core_type Qt6::Core TYPE)
    if (NOT qt_core_type STREQUAL "STATIC_LIBRARY")
        message(FATAL_ERROR "WAKEGUARD_STATIC requires a static Qt installation. Check Qt6_DIR.")
    endif()
endif()

if (MSVC)
    add_compile_options(/utf-8)
    if (WAKEGUARD_STATIC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
endif()

set(WAKE_GUARD_SOURCES
    main.cpp
    src/MainWindow.cpp
    src/AppController.cpp
    src/IdleMonitor.cpp
    src/KeepAwakeEngine.cpp
    src/InputSimulator.cpp
    src/PowerRequest.cpp
    src/SettingsManager.cpp
    src/StartupManager.cpp
)

set(WAKE_GUARD_HEADERS
    src/MainWindow.h
    src/AppController.h
    src/IdleMonitor.h
    src/KeepAwakeEngine.h
    src/InputSimulator.h
    src/SettingsManager.h
    src/StartupManager.h
    src/Types.h
)

qt6_add_executable(WakeGuard WIN32
    ${WAKE_GUARD_SOURCES}
    ${WAKE_GUARD_HEADERS}
)

target_link_libraries(WakeGuard PRIVATE Qt6::Widgets)

include(CTest)
if (BUILD_TESTING)
    qt6_add_executable(ControllerTests tests/ControllerTests.cpp src/AppController.cpp src/KeepAwakeEngine.cpp)
    target_include_directories(ControllerTests PRIVATE src)
    add_test(NAME controller COMMAND ControllerTests)

    qt6_add_executable(SettingsTests tests/SettingsTests.cpp src/SettingsManager.cpp)
    target_include_directories(SettingsTests PRIVATE src)
    add_test(NAME settings COMMAND SettingsTests)
endif()

if (WIN32)
    target_link_libraries(WakeGuard PRIVATE user32)
    if (WAKEGUARD_STATIC)
        qt6_import_plugins(WakeGuard INCLUDE_BY_TYPE platforms Qt6::QWindowsIntegrationPlugin)
    endif()
endif()
