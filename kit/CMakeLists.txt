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
        accents.h
        thememanager.h
        thememanager.cpp
        colorscheme.h
        colorscheme.cpp
        gtktheme.h
        gtktheme.cpp
        firefoxtheme.h
        firefoxtheme.cpp
        shellask.h
        textfold.h
        openfiles.h
        openfiles.cpp
        positions.h
        positions.cpp
        filebrowser.h
        filebrowser.cpp
        windowmetrics.h
        aura.h
        aura.cpp
        sky.h
        sky.cpp
        sun.h
        appcontrols.h
        appcontrols.cpp

    RESOURCES
        icons/settings-back.svg
        icons/action-search.svg
        icons/settings-appearance.svg
        icons/settings-airi.svg
        icons/settings-accessibility.svg
        icons/settings-desktop.svg
        icons/settings-network.svg
        icons/settings-web.svg
        icons/settings-memory.svg
        icons/settings-bluetooth.svg
        icons/settings-display.svg
        icons/settings-printers.svg
        icons/settings-region.svg
        icons/settings-default-apps.svg
        icons/settings-updates.svg
        icons/settings-windows.svg
        icons/settings-sound.svg
        icons/settings-notifications.svg
        icons/settings-power.svg
        icons/settings-keyboard.svg
        icons/settings-account.svg
        icons/settings-permissions.svg
        icons/settings-about.svg
        icons/shell-launcher.svg
        icons/shell-settings.svg
        icons/shell-overview.svg
        icons/shell-bell.svg
        icons/shell-clipboard.svg
        icons/shell-power.svg
        icons/shell-wifi.svg
        icons/shell-offline.svg
        icons/shell-sound.svg
        icons/shell-sun.svg
        icons/shell-mute.svg
        icons/weather-veil.svg
        icons/weather-clouds.svg
        icons/weather-rain.svg
        icons/weather-snow.svg
        icons/weather-storm.svg
        icons/weather-fog.svg
        icons/shell-battery.svg
        icons/app-terminal.svg
        icons/shell-moon.svg
        icons/shell-bell-off.svg
        icons/shell-wired.svg
        icons/shell-wifi-good.svg
        icons/shell-wifi-ok.svg
        icons/shell-wifi-weak.svg
        icons/shell-bluetooth.svg
        icons/shell-bluetooth-connected.svg
        icons/shell-bluetooth-off.svg
        icons/shell-volume-low.svg
        icons/shell-volume-medium.svg
        icons/shell-battery-charging.svg
        icons/action-refresh.svg
        icons/action-lock.svg
        icons/action-suspend.svg
        icons/action-logout.svg
        icons/action-restart.svg
        icons/action-download.svg
        icons/action-open.svg
        icons/action-warning.svg
        icons/action-run.svg
        icons/action-login.svg
        icons/device-headphones.svg
        icons/device-mouse.svg
        icons/device-phone.svg
        icons/device-screensaver.svg
        icons/device-app.svg
        icons/file-generic.svg
        icons/file-text.svg
        icons/file-image.svg
        icons/file-audio.svg
        icons/file-video.svg
        icons/file-archive.svg
        icons/app-calculator.svg
        icons/app-calendar.svg
        icons/app-editor.svg
        icons/app-files.svg
        icons/app-media.svg
        icons/app-monitor.svg
        icons/app-disks.svg
        icons/app-usb.svg
        icons/app-torrent.svg
        icons/app-store.svg
        icons/app-notes.svg
        icons/app-pdf.svg
        icons/app-photos.svg
        icons/app-shot.svg
        icons/app-settings.svg
        icons/window-maximize.svg
        icons/window-restore.svg
        icons/window-minimize.svg
        icons/window-close.svg
        icons/window-menu.svg
        icons/place-home.svg
        icons/place-documents.svg
        icons/place-pictures.svg
        icons/place-music.svg
        icons/place-download.svg
        icons/place-desktop.svg
        icons/place-videos.svg
        icons/place-drive.svg
        icons/place-trash.svg
        icons/place-folder.svg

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
        NScrollBar.qml
        NMenu.qml
        NMenuItem.qml
        NComboBox.qml
        NDialog.qml
        NFileDialog.qml
        NAiri.qml
        NAiriLight.qml
        NPear.qml
        NSky.qml
        NPasswordLine.qml
        NCalmMenu.qml
        NPill.qml
        NPress.qml
        NConstellation.qml
        NLogo.qml
        NCorner.qml
        NVerbs.qml
        NList.qml
        NMarginNote.qml
)

# Chargement des traductions, pour les main.cpp (kit/translations.h), et la
# langue de Nashi (kit/language.h)
target_sources(nashi-kit PRIVATE translations.h translations.cpp language.h language.cpp)
target_include_directories(nashi-kit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Catalogue nashi-kit, embarqué sous :/i18n
qt_add_translations(nashi-kit
    SOURCE_TARGETS nashi-kit
    TS_FILE_BASE nashi-kit
    TS_FILE_DIR i18n
    RESOURCE_PREFIX /i18n
    LUPDATE_OPTIONS -no-obsolete -locations none
)

target_link_libraries(nashi-kit
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
    PRIVATE
        Qt6::DBus
        KF6::ConfigCore
)
