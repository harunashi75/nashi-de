# NashiKit : thème et composants partagés par le shell et les apps
# Nashi (import NashiKit). Bibliothèque statique : chaque exécutable
# l'embarque, rien à installer à part.
#
# Un exécutable qui l'utilise lie nashi-kitplugin et déclare le
# plugin dans son main.cpp :
#   #include <QtQml/qqmlextensionplugin.h>
#   Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

qt_add_library(nashi-kit STATIC)

set_source_files_properties(Theme.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(nashi-kit
    URI NashiKit
    VERSION 1.0

    SOURCES
        thememanager.h
        thememanager.cpp

    QML_FILES
        Theme.qml
        NIcon.qml
        NSlider.qml
        NWindow.qml
        NWindowButton.qml
        NSwitch.qml
        NCard.qml
        NButton.qml
        NSegmented.qml
        NTextField.qml
        NWallpaper.qml
)

target_link_libraries(nashi-kit
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
)
