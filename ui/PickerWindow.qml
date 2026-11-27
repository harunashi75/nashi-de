import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

// Sélecteur de fenêtres : calque plein écran sur la couche "Overlay",
// affiché seulement quand le sélecteur est ouvert (sinon il
// bloquerait les clics vers les applications).
Window {
    id: pickerWindow

    required property var shell

    function open(windows, appName, appIcon, desktopId) {
        picker.open(windows, appName, appIcon, desktopId)
    }

    function close() {
        picker.close()
    }

    // Thème relayé depuis la fenêtre principale
    readonly property color accentColor: shell.accentColor
    readonly property color borderColor: shell.borderColor
    readonly property color cardColor: shell.cardColor
    readonly property color hairlineColor: shell.hairlineColor
    readonly property color strongGlassColor: shell.strongGlassColor
    readonly property color textColor: shell.textColor
    readonly property color mutedTextColor: shell.mutedTextColor
    readonly property color subtleTextColor: shell.subtleTextColor
    readonly property bool darkMode: shell.darkMode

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
