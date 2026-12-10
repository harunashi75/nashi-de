import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Lanceur : calque plein écran sur la couche "Overlay", affiché
// seulement quand il est ouvert. Avec le dock, le panneau du lanceur est
// centré au-dessus de lui ; sinon c'est la barre « Demande », là où
// l'accueil montre la sienne. Il prend le clavier en exclusivité
// (la saisie marche sans cliquer d'abord) et un clic en dehors le
// ferme.
Window {
    id: launcherWindow

    // Distance entre le bas de l'écran et le bas du panneau
    property int bottomOffset: 90

    property bool opened: false

    readonly property bool barMode: ThemeManager.bottomStyle === "bar"

    function toggle() {
        if (opened)
            close()
        else
            open()
    }

    function open(text) {
        opened = true
        if (barMode)
            askBar.prepare(text)
        else
            launcher.prepare()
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
    LayerShell.Window.scope: barMode ? "dock" : "nashi-launcher"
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

        visible: !launcherWindow.barMode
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

    AskBar {
        id: askBar

        visible: launcherWindow.barMode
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
