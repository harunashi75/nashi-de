import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Calme, interface éphémère : le seul contrôle utile, au milieu de l'écran,
// le temps d'en avoir besoin. Il vient des touches du clavier (volume,
// luminosité, micro) ou d'une demande (« volume 30 »), se règle en glissant,
// puis s'efface seul.
Window {
    id: ephemeral

    property string mode: "volume"
    // Micro : 1 ouvert, 0 coupé (pas de curseur)
    property int microphone: 1
    property bool shown: false

    function show(mode, value) {
        ephemeral.mode = mode
        if (mode === "microphone")
            microphone = value ?? 1
        shown = true
        hideTimer.restart()
    }

    readonly property bool adjustable: mode !== "microphone"
    readonly property bool muted: mode === "volume" && AudioControl.muted
    readonly property int level: mode === "volume" ? AudioControl.volume
        : mode === "brightness" ? DisplayControl.brightness : microphone * 100

    readonly property string label: mode === "volume" ? qsTr("VOLUME")
        : mode === "brightness" ? qsTr("LUMIÈRE") : qsTr("MICRO")
    readonly property string valueText: mode === "microphone"
        ? (microphone ? qsTr("ouvert") : qsTr("coupé"))
        : muted ? qsTr("coupé") : String(level)

    function set(fraction) {
        const value = Math.round(Math.max(0, Math.min(1, fraction)) * 100)
        if (mode === "volume") {
            if (AudioControl.muted && value > 0)
                AudioControl.setMuted(false)
            AudioControl.setVolume(value)
        } else if (mode === "brightness") {
            // Jamais un écran tout noir
            DisplayControl.setBrightness(Math.max(1, value))
        }
        hideTimer.restart()
    }

    visible: shown || content.opacity > 0
    title: "Nashi Calme"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    width: 440
    height: 190

    LayerShell.Window.scope: "nashi-osd"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    // Sans ancre : au milieu de l'écran
    LayerShell.Window.anchors: LayerShell.Window.AnchorNone
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    Timer {
        id: hideTimer
        interval: 2600
        onTriggered: {
            if (drag.pressed || hover.hovered)
                restart()
            else
                ephemeral.shown = false
        }
    }

    HoverHandler { id: hover }

    Rectangle {
        id: content

        anchors.fill: parent
        radius: 14
        color: Calme.paper
        opacity: ephemeral.shown ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Calme.normal } }

        Accessible.role: ephemeral.adjustable ? Accessible.Slider : Accessible.StaticText
        Accessible.name: ephemeral.label + " " + ephemeral.valueText

        Column {
            anchors.centerIn: parent
            width: parent.width - 80
            spacing: 14

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: ephemeral.label
                color: Calme.soft
                font { family: Calme.font; pixelSize: 12; letterSpacing: 3 }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: ephemeral.valueText
                color: Calme.ink
                font { family: Calme.font; pixelSize: 46; weight: Font.ExtraLight }
            }

            // Un trait, et un point qu'on fait glisser
            Item {
                id: track

                width: parent.width
                height: 24
                visible: ephemeral.adjustable

                readonly property real fraction: ephemeral.muted ? 0 : ephemeral.level / 100

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: 1
                    color: Calme.line
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width * track.fraction
                    height: 1
                    color: Calme.ink
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    x: parent.width * track.fraction - width / 2
                    width: 9
                    height: 9
                    radius: 4.5
                    color: Calme.ink
                }

                MouseArea {
                    id: drag

                    anchors.fill: parent
                    anchors.margins: -8
                    cursorShape: Qt.PointingHandCursor
                    onPressed: mouse => ephemeral.set((mouse.x - 8) / track.width)
                    onPositionChanged: mouse => {
                        if (pressed)
                            ephemeral.set((mouse.x - 8) / track.width)
                    }
                    onWheel: wheel => ephemeral.set(track.fraction + (wheel.angleDelta.y > 0 ? 0.05 : -0.05))
                }
            }
        }
    }
}
