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

qt_standard_project_setup()

qt_add_executable(nashi-desktop
    src/main.cpp

    src/applauncher.h
    src/applauncher.cpp

    src/appscanner.h
    src/appscanner.cpp

    src/controls/audiocontrol.h
    src/controls/audiocontrol.cpp

    src/controls/networkcontrol.h
    src/controls/networkcontrol.cpp

    src/controls/bluetoothcontrol.h
    src/controls/bluetoothcontrol.cpp

    src/controls/displaycontrol.h
    src/controls/displaycontrol.cpp

    src/controls/powercontrol.h
    src/controls/powercontrol.cpp

    src/taskmanager.h
    src/taskmanager.cpp

    src/managers/thememanager.h
    src/managers/thememanager.cpp

    src/appfiltermodel.cpp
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
        ui/Dock.qml
        ui/DockWindow.qml
        ui/PickerWindow.qml
        ui/PopupsWindow.qml
        ui/DockItem.qml
        ui/Launcher.qml
        ui/StatusPill.qml
        ui/ClockCard.qml
        ui/LauncherWindow.qml
        ui/ShelfWindow.qml
        ui/CalculatorPopup.qml
        ui/StatusPanel.qml
        ui/StatusPanelWindow.qml
        ui/DockPopupWindow.qml
        ui/TopWindow.qml
        ui/NIcon.qml
        ui/NSlider.qml
        ui/QuickSettings.qml
        ui/WindowPicker.qml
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
        ui/notifications/NotificationPopup.qml
)

target_include_directories(nashi-desktop
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(nashi-desktop
    PRIVATE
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