import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Lanceur du dock : calque plein écran sur la couche "Overlay", affiché
// seulement quand il est ouvert, son panneau centré au-dessus du dock. Il
// prend le clavier en exclusivité (la saisie marche sans cliquer d'abord)
// et un clic en dehors le ferme. Avec la barre « Demande », voir
// AskWindow.qml.
Window {
    id: launcherWindow

    // Distance entre le bas de l'écran et le bas du panneau
    property int bottomOffset: 90

    property bool opened: false

    function toggle() {
        if (opened)
            close()
        else
            open()
    }

    function open() {
        opened = true
        launcher.prepare()
    }

    function close() {
        opened = false
    }

    visible: opened
    title: "Nashi Launcher"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-launcher"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityExclusive

    // Clic en dehors : ferme
    MouseArea {
        anchors.fill: parent

        onClicked: launcherWindow.close()
    }

    Launcher {
        id: launcher

        width: Math.min(560, parent.width * 0.94)
        height: implicitHeight
        maximumHeight: parent.height - launcherWindow.bottomOffset - Theme.desktopContentTop

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: launcherWindow.bottomOffset

        opacity: launcherWindow.opened ? 1 : 0
        scale: launcherWindow.opened ? 1 : 0.97
        transformOrigin: Item.Bottom

        Behavior on opacity {
            NumberAnimation {
                duration: Theme.motionFast
            }
        }

        Behavior on scale {
            NumberAnimation {
                duration: Theme.motionFast
                easing.type: Easing.OutCubic
            }
        }

        onCloseRequested: launcherWindow.close()
    }
}
