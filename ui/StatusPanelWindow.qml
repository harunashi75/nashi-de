import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

// Panneau d'état : calque plein écran sur la couche "Overlay", affiché
// seulement quand il est ouvert ; un clic en dehors le ferme.
Window {
    id: statusWindow

    required property var shell

    property bool open: false
    property alias powerMenuOpen: panel.powerMenuOpen

    function toggle() {
        open = !open
    }

    function close() {
        open = false
    }

    onOpenChanged: {
        if (open && PowerControl)
            PowerControl.refreshCapabilities()

        if (!open)
            panel.powerMenuOpen = false
    }

    visible: open
    title: "Nashi Status"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-status"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    MouseArea {
        anchors.fill: parent

        onClicked: statusWindow.close()
    }

    StatusPanel {
        id: panel

        // Sous la pastille d'état (haut à droite)
        x: parent.width - width - 16
        y: 66

        textColor: shell.textColor
        mutedColor: shell.mutedTextColor
        accentColor: shell.accentColor
        accentSecondaryColor: shell.accentSecondaryColor
        glassColor: shell.strongGlassColor
        borderColor: shell.borderColor
        hairlineColor: shell.hairlineColor
        dark: shell.darkMode

        themeMode: shell.themeMode
        paletteName: shell.nashiPalette

        onCloseRequested: statusWindow.close()
    }
}
