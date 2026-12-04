cmake_minimum_required(VERSION 3.20)
project(PastelKeys VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus Test)
find_package(LayerShellQt REQUIRED)
find_package(KF6StatusNotifierItem REQUIRED)
find_package(KF6DBusAddons REQUIRED)
find_package(KF6GuiAddons REQUIRED)

# ---- pure / testable core (no GUI widgets) ----
add_library(pastelkeys_core STATIC
    src/core/EvdevCodes.h      src/core/EvdevCodes.cpp
    src/core/KeyboardState.h
    src/core/Layout.h          src/core/Layout.cpp
    src/core/Settings.h        src/core/Settings.cpp
    src/core/Placement.h       src/core/Placement.cpp
)
target_include_directories(pastelkeys_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(pastelkeys_core PUBLIC Qt6::Core)

# ---- application ----
add_executable(pastelkeys
    src/main.cpp
    src/app/Application.h              src/app/Application.cpp
    src/inject/IInputBackend.h
    src/inject/NullBackend.h
    src/inject/UinputBackend.h         src/inject/UinputBackend.cpp
    src/inject/ClipboardInjector.h     src/inject/ClipboardInjector.cpp
    src/inject/InputController.h       src/inject/InputController.cpp
    src/theme/Theme.h                  src/theme/Theme.cpp
    src/ui/KeyButton.h                 src/ui/KeyButton.cpp
    src/ui/KeyboardWindow.h            src/ui/KeyboardWindow.cpp
    src/system/TrayController.h        src/system/TrayController.cpp
    src/system/Autostart.h             src/system/Autostart.cpp
    resources/resources.qrc
)
target_include_directories(pastelkeys PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(pastelkeys PRIVATE
    PASTELKEYS_VERSION="${PROJECT_VERSION}")
target_link_libraries(pastelkeys PRIVATE
    pastelkeys_core
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::DBus
    LayerShellQt::Interface
    KF6::StatusNotifierItem
    KF6::DBusAddons
    KF6::GuiAddons
)

include(GNUInstallDirs)
install(TARGETS pastelkeys RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES resources/desktop/pastelkeys.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(DIRECTORY resources/icons/hicolor/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor)
install(FILES resources/icons/pastelkeys.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME pastelkeys.svg)
install(FILES README.md CHANGELOG.md LICENSE docs/LINUX-INTEGRATION.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(FILES packaging/99-pastelkeys.rules
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/udev/rules.d)
install(FILES packaging/modules-load.d/uinput.conf
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/modules-load.d)

# ---- tests ----
enable_testing()
foreach(t tst_mapping tst_state tst_layout tst_placement tst_settings)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE pastelkeys_core Qt6::Test)
    add_test(NAME ${t} COMMAND ${t})
endforeach()
