import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// « Paramètres rapides » : calque plein écran sur la couche "Overlay",
// affiché seulement quand il est ouvert ; un clic en dehors le ferme.
Window {
    id: statusWindow

    property bool open: false

    // Haut du panneau (sous la barre du haut)
    property int topOffset: 78
    property alias powerMenuOpen: panel.powerMenuOpen
    property alias doNotDisturb: panel.doNotDisturb

    signal doNotDisturbToggled()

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

    QuickPanel {
        id: panel

        // Sous la barre, aligné sur son bord droit
        x: parent.width - width - Theme.desktopSideInset
        y: statusWindow.topOffset

        onCloseRequested: statusWindow.close()
        onDoNotDisturbToggled: statusWindow.doNotDisturbToggled()
    }
}
