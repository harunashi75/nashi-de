import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiKit

// Infobulle de la barre du haut. La fenêtre de la barre s'arrête sous
// la barre : l'infobulle a donc sa propre petite surface.
Window {
    id: tip

    required property Item target
    required property string text
    property bool wanted: false
    property bool shown: false
    property real rightMargin: 0

    onWantedChanged: {
        if (!wanted)
            shown = false
    }

    Timer {
        interval: 500
        running: tip.wanted && tip.text !== ""
        onTriggered: {
            const bar = tip.target.Window.window
            const center = tip.target.mapToItem(null, tip.target.width / 2, 0).x
            tip.screen = bar.screen
            // Centrée sous le bouton, sans sortir de l'écran
            tip.rightMargin = Math.max(8, Math.min(bar.width - tip.width - 8,
                bar.width - center - tip.width / 2))
            tip.shown = true
        }
    }

    visible: shown
    title: "Nashi Tooltip"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowTransparentForInput
    transientParent: null
    width: Math.ceil(label.width) + 24
    height: Math.ceil(label.height) + 16

    LayerShell.Window.scope: "nashi-tooltip"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorRight
    LayerShell.Window.margins.top: Theme.desktopTopInset + Theme.topBarHeight + 8
    LayerShell.Window.margins.right: rightMargin
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusMenuItem
        color: Theme.panelColor
        border.color: Theme.borderColor

        Text {
            id: label

            anchors.centerIn: parent
            width: Math.min(implicitWidth, 300)
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: tip.text
            color: Theme.textColor
            font.pixelSize: Theme.fontSmall
        }
    }
}
