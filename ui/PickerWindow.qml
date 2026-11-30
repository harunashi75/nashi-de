import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Sélecteur de fenêtres : calque plein écran sur la couche "Overlay",
// affiché seulement quand le sélecteur est ouvert (sinon il
// bloquerait les clics vers les applications).
Window {
    id: pickerWindow

    function open(windows, appName, appIcon, desktopId) {
        picker.open(windows, appName, appIcon, desktopId)
    }

    function close() {
        picker.close()
    }

    visible: picker.visible
    title: "Nashi Window Picker"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-picker"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityExclusive

    WindowPicker {
        id: picker
    }
}
