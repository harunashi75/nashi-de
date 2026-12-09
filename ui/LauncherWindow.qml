import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Lanceur : calque plein écran sur la couche "Overlay", affiché
// seulement quand il est ouvert. La barre est centrée au-dessus du
// dock, là où l'accueil montre la sienne. Il prend le clavier en exclusivité
// (la saisie marche sans cliquer d'abord) et un clic en dehors le
// ferme.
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

    function open(text) {
        opened = true
        launcher.prepare(text)
    }

    signal pulseRequested()

    function close() {
        opened = false
    }

    visible: opened
    title: "Nashi Launcher"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    // « dock » : sinon KWin le prend pour une fenêtre ordinaire et anime son
    // ouverture, barre comprise, alors que celle de l'accueil est déjà là
    LayerShell.Window.scope: "dock"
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

        width: Math.min(760, parent.width - 32)
        height: implicitHeight
        maximumHeight: parent.height - launcherWindow.bottomOffset - Theme.desktopContentTop

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: launcherWindow.bottomOffset

        opened: launcherWindow.opened

        onCloseRequested: launcherWindow.close()
        onPulseRequested: launcherWindow.pulseRequested()
    }
}
