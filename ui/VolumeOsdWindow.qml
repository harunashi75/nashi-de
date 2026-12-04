import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Indicateur de volume (maquette : #osd) : petite pastille au-dessus
// du dock, affichée quand on change le volume au clavier, qui
// s'efface seule après 1,2 s.
Window {
    id: osdWindow

    // Pastille visible (la fenêtre reste ouverte pendant le fondu)
    property bool shown: false

    // Hauteur à laisser libre en bas (place du dock)
    property int bottomOffset: 90

    function show() {
        shown = true
        hideTimer.restart()
    }

    readonly property int level: AudioControl.volume
    readonly property bool muted: AudioControl.muted

    visible: shown || card.opacity > 0
    title: "Nashi OSD"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: card.width
    height: card.height + 20

    // Le dock ne réserve sa place qu'en mode « toujours visible » : on
    // ignore les zones réservées (-1) et on compte sa hauteur nous-mêmes.
    LayerShell.Window.scope: "nashi-osd"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: bottomOffset
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    Timer {
        id: hideTimer

        interval: 1200
        onTriggered: osdWindow.shown = false
    }

    Rectangle {
        id: card

        width: 250
        height: 46

        y: osdWindow.shown ? 0 : 20

        radius: 22

        color: Theme.controlColor
        border.color: Theme.borderColor
        border.width: 1

        opacity: osdWindow.shown ? 1 : 0

        Behavior on opacity {
            NumberAnimation {
                duration: 200 * Theme.motionScale
            }
        }

        Behavior on y {
            NumberAnimation {
                duration: 200 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }

        Row {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16

            spacing: 10

            NIcon {
                anchors.verticalCenter: parent.verticalCenter

                name: osdWindow.muted || osdWindow.level === 0
                    ? "audio-volume-muted-symbolic"
                    : osdWindow.level < 34
                        ? "audio-volume-low-symbolic"
                        : osdWindow.level < 67
                            ? "audio-volume-medium-symbolic"
                            : "audio-volume-high-symbolic"
                tint: Theme.textColor
                size: 18
            }

            // Barre
            Rectangle {
                id: bar

                anchors.verticalCenter: parent.verticalCenter

                width: parent.width - 18 - valueText.width - 2 * parent.spacing
                height: 7
                radius: 4

                color: Theme.panelCardColor

                Rectangle {
                    width: osdWindow.muted
                        ? 0
                        : bar.width * Math.max(0, Math.min(100, osdWindow.level)) / 100
                    height: parent.height
                    radius: parent.radius

                    color: Theme.accentColor

                    Behavior on width {
                        NumberAnimation {
                            duration: 120 * Theme.motionScale
                        }
                    }
                }
            }

            Text {
                id: valueText

                anchors.verticalCenter: parent.verticalCenter

                width: 30
                horizontalAlignment: Text.AlignRight

                text: osdWindow.muted ? "—" : osdWindow.level
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: Font.Bold
            }
        }
    }
}
