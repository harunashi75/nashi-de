import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

// Lanceur d'applications : calque plein écran sur la couche "Overlay",
// affiché seulement quand il est ouvert. Il prend le clavier en
// exclusivité (la saisie marche sans cliquer d'abord) et un clic en
// dehors le ferme.
Window {
    id: launcherWindow

    required property var shell

    function toggle() {
        launcher.toggle()
    }

    function close() {
        launcher.close()
    }

    // Thème relayé (Launcher lit Window.window)
    readonly property color accentColor: shell.accentColor
    readonly property color borderColor: shell.borderColor
    readonly property color hairlineColor: shell.hairlineColor
    readonly property color strongGlassColor: shell.strongGlassColor
    readonly property color textColor: shell.textColor
    readonly property color mutedTextColor: shell.mutedTextColor
    readonly property color subtleTextColor: shell.subtleTextColor
    readonly property string serifFamily: shell.serifFamily
    readonly property bool darkMode: shell.darkMode

    visible: launcher.visible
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

    // Voile léger + clic en dehors pour fermer
    Rectangle {
        anchors.fill: parent

        color: Qt.rgba(0.2, 0.1, 0.25, launcher.visible ? 0.18 : 0)

        Behavior on color {
            ColorAnimation {
                duration: 160
            }
        }

        MouseArea {
            anchors.fill: parent

            onClicked: launcher.close()
        }
    }

    Launcher {
        id: launcher

        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(
            80,
            (parent.height - height) / 2 - 40
        )
    }
}
