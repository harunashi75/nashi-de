cmake_minimum_required(VERSION 3.20)

project(nashi-desktop
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    QuickControls2
    DBus
)

find_package(KF6Service REQUIRED)
find_package(KF6KIO REQUIRED)
find_package(KF6GlobalAccel REQUIRED)

# REQUIRES 6.5 : les modules QML sont embarqués sous qrc:/qt/qml/,
# chemin d'import par défaut. Sans ça, le qmldir finit sous :/NashiUI/
# et le binaire installé ne trouve plus Main.qml (écran noir).
qt_standard_project_setup(REQUIRES 6.5)

# Thème et composants partagés avec les apps (import NashiKit)
add_subdirectory(kit)

# Logique sans interface (contrôles système, pont KWin, fenêtres),
# partagée avec les tests
add_library(nashi-logic STATIC
    src/controls/controllogic.h
    src/controls/controllogic.cpp

    src/services/windowbridgelogic.h
    src/services/windowbridgelogic.cpp

    src/taskmanager.h
    src/taskmanager.cpp

    # Contrôles système, partagés avec l'app Réglages
    src/controls/audiocontrol.h
    src/controls/audiocontrol.cpp

    src/controls/displaycontrol.h
    src/controls/displaycontrol.cpp

    src/controls/networkcontrol.h
    src/controls/networkcontrol.cpp

    src/controls/wifinetworks.h
    src/controls/wifinetworks.cpp

    src/controls/bluetoothcontrol.h
    src/controls/bluetoothcontrol.cpp

    src/controls/powercontrol.h
    src/controls/powercontrol.cpp
)

target_include_directories(nashi-logic
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(nashi-logic
    PUBLIC
        Qt6::Core
        Qt6::DBus
)

# TaskManager est exposé au QML (qmlsingletons.h) : ses métadonnées
# doivent être visibles de l'enregistrement des types QML.
qt_extract_metatypes(nashi-logic)

qt_add_executable(nashi-desktop
    src/main.cpp

    src/applauncher.h
    src/applauncher.cpp

    src/appscanner.h
    src/appscanner.cpp

    src/qmlsingleton.h
    src/qmlsingletons.h

    src/appfiltermodel.h
    src/appfiltermodel.cpp

    src/favoritesmanager.h
    src/favoritesmanager.cpp

    src/managers/notificationmanager.h
    src/managers/notificationmanager.cpp

    src/services/notificationservice.h
    src/services/notificationservice.cpp

    src/services/kwinbridge.h
    src/services/kwinbridge.cpp

    src/services/shortcutmanager.h
    src/services/shortcutmanager.cpp
)

qt_add_qml_module(nashi-desktop
    URI NashiUI
    VERSION 1.0

    QML_FILES
        ui/Main.qml
        ui/DesktopBackground.qml
        ui/Dock.qml
        ui/DockWindow.qml
        ui/PickerWindow.qml
        ui/PopupsWindow.qml
        ui/DockItem.qml
        ui/Launcher.qml
        ui/launcher/AppTile.qml
        ui/StatusPill.qml
        ui/ClockCard.qml
        ui/LauncherWindow.qml
        ui/ShelfWindow.qml
        ui/CalculatorPopup.qml
        ui/StatusPanel.qml
        ui/statuspanel/StatusTile.qml
        ui/statuspanel/StatusPowerButton.qml
        ui/statuspanel/StatusMenuRow.qml
        ui/StatusPanelWindow.qml
        ui/DockPopupWindow.qml
        ui/SearchWindow.qml
        ui/VolumeOsdWindow.qml
        ui/DesktopMenuWindow.qml
        ui/TopWindow.qml
        ui/QuickSettings.qml
        ui/WindowPicker.qml
        ui/picker/WindowCard.qml
        ui/picker/WindowCardButton.qml
        ui/island/DynamicIsland.qml

        ui/quicksettings/NetworkCard.qml
        ui/quicksettings/AppearanceCard.qml
        ui/quicksettings/PaletteRow.qml
        ui/quicksettings/BluetoothDevices.qml
        ui/quicksettings/FocusCard.qml
        ui/quicksettings/VolumeSlider.qml
        ui/quicksettings/BrightnessSlider.qml
        ui/quicksettings/BluetoothCard.qml

        ui/notifications/NotificationCenter.qml
        ui/notifications/NotificationCard.qml
        ui/notifications/NotificationPopup.qml
)

target_include_directories(nashi-desktop
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(nashi-desktop
    PRIVATE
        nashi-logic
        nashi-kitplugin
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::DBus
        KF6::Service
        KF6::KIOCore
        KF6::KIOGui
        KF6::GlobalAccel
)

# ============================================================
# Chemins et installation
#
#   cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr/local
#   cmake --build build -j
#   sudo cmake --install build
#
# Le préfixe (/usr/local par défaut) et chaque dossier GNU
# (CMAKE_INSTALL_BINDIR, CMAKE_INSTALL_LIBEXECDIR, ...) se règlent
# à la configuration. DESTDIR est respecté pour l'empaquetage.
# ============================================================

include(GNUInstallDirs)

set(NASHI_DATA_DIR "${CMAKE_INSTALL_DATADIR}/nashi")

# Les gestionnaires de connexion (SDDM, Plasma Login Manager…) ne
# lisent pas tous /usr/local/share : par défaut, la session va dans
# /usr/share quel que soit le préfixe. Un paquet avec le préfixe /usr
# n'y voit aucune différence.
set(NASHI_WAYLAND_SESSIONS_DIR
    "/usr/share/wayland-sessions"
    CACHE PATH
    "Dossier des sessions Wayland lu par le gestionnaire de connexion"
)

# Indice pour l'agent polkit ; nashi-session-run essaie aussi les
# emplacements courants des distributions s'il n'est pas trouvé ici.
find_program(NASHI_POLKIT_AGENT
    NAMES polkit-kde-authentication-agent-1
    PATHS
        /usr/lib
        /usr/libexec
        /usr/libexec/kf6
        /usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/libexec
    NO_DEFAULT_PATH
)

if(NASHI_POLKIT_AGENT)
    set(NASHI_POLKIT_AGENT_HINT "${NASHI_POLKIT_AGENT}")
else()
    set(NASHI_POLKIT_AGENT_HINT "")
endif()

# Le shell cherche le script KWin d'abord dans les sources quand il
# tourne depuis ce dossier de build, puis à l'emplacement installé.
target_compile_definitions(nashi-desktop
    PRIVATE
        NASHI_BUILD_DIR="${CMAKE_CURRENT_BINARY_DIR}"
        NASHI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        NASHI_INSTALL_DATA_DIR="${CMAKE_INSTALL_FULL_DATADIR}/nashi"
)

# Scripts de session : les chemins installés y sont écrits ici.
set(NASHI_BIN_PATH "${CMAKE_INSTALL_FULL_BINDIR}/nashi-desktop")
set(NASHI_SESSION_RUN_PATH "${CMAKE_INSTALL_FULL_LIBEXECDIR}/nashi-session-run")
set(NASHI_STARTNASHI_PATH "${CMAKE_INSTALL_FULL_BINDIR}/startnashi")

configure_file(
    session/startnashi.in
    ${CMAKE_CURRENT_BINARY_DIR}/session/startnashi
    @ONLY
)

configure_file(
    session/nashi-session-run.in
    ${CMAKE_CURRENT_BINARY_DIR}/session/nashi-session-run
    @ONLY
)

configure_file(
    session/nashi.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/session/nashi.desktop
    @ONLY
)

install(TARGETS nashi-desktop
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/session/startnashi
    DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/session/nashi-session-run
    DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/session/nashi.desktop
    DESTINATION ${NASHI_WAYLAND_SESSIONS_DIR}
)

install(DIRECTORY kwin/nashi-bridge
    DESTINATION ${NASHI_DATA_DIR}/kwin
)

# Schémas appliqués aux applications KDE par le changement de thème
install(FILES
        data/color-schemes/NashiDark.colors
        data/color-schemes/NashiLight.colors
    DESTINATION ${CMAKE_INSTALL_DATADIR}/color-schemes
)

install(FILES LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/nashi-desktop
)

# ============================================================
# Apps Nashi (même thème que le shell, via NashiKit)
# ============================================================

add_subdirectory(apps/settings)

# ============================================================
# Tests : cmake --build build && ctest --test-dir build
# ============================================================

option(NASHI_BUILD_TESTS "Compiler les tests (Qt Test)" ON)

if(NASHI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()