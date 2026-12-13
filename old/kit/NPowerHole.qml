pragma ComponentBehavior: Bound

import QtQuick

// Le trou noir de l'alimentation : on l'ouvre, puis on maintient l'action
// voulue. Rien ne s'éteint sur un clic perdu. N'importe que QtQuick.
Item {
    id: hole

    // { id, text }
    property var entries: []
    property string label: ""
    property string hint: ""
    property bool open: false
    // En quart de cercle autour du trou, au lieu d'une rangée
    property bool radial: false
    property color ink: "#f3f0ff"
    property color soft: "#b7b2cc"

    signal chosen(string id)

    readonly property var tones: entries.length > 3
        ? ["#b7a8ff", "#8fd8ff", "#9ff0c4", "#f6cf85", "#ff9fb2"] : ["#b7a8ff", "#f6cf85", "#ff9fb2"]

    implicitWidth: 56
    implicitHeight: 56

    NAstre {
        objectName: "powerButton"
        x: 0
        y: 0
        width: 56
        radius: 19
        tone: "#ff9fb2"
        Accessible.name: hole.label
        onClicked: hole.open = !hole.open

        Rectangle {
            x: 28 - 17; y: 2
            width: 34; height: 34; radius: 17
            color: "#000000"
        }
    }

    Item {
        visible: hole.open

        Repeater {
            model: hole.entries

            delegate: Item {
                id: choice

                required property var modelData
                required property int index

                property real progress: 0
                // Le centre de son astre, depuis le coin du trou noir
                readonly property real angle: Math.PI * (1.02 + index * 0.115)
                readonly property real centreX: hole.radial ? 28 + Math.cos(angle) * 190
                    : -52 - (hole.entries.length - 1 - index) * 90
                readonly property real centreY: hole.radial ? 28 + Math.sin(angle) * 190 : 16

                x: centreX - width / 2
                y: centreY - orb.radius

                width: orb.implicitWidth
                height: orb.implicitHeight

                NumberAnimation {
                    id: filling
                    target: choice
                    property: "progress"
                    from: 0
                    to: 1
                    duration: 1200
                    onFinished: {
                        hole.open = false
                        hole.chosen(choice.modelData.id)
                    }
                }
                function start() { filling.restart() }
                function stop() {
                    filling.stop()
                    progress = 0
                }

                NAstre {
                    id: orb
                    radius: hole.radial ? 17 : 22
                    ink: hole.ink
                    soft: hole.soft
                    tone: hole.tones[choice.index % hole.tones.length]
                    label: choice.modelData.text
                    selected: choice.progress > 0
                    Keys.onSpacePressed: event => { if (!event.isAutoRepeat) choice.start() }
                    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) choice.start() }
                    Keys.onReleased: event => { if (!event.isAutoRepeat) choice.stop() }
                    Accessible.onPressAction: hole.chosen(choice.modelData.id)
                }
                // L'anneau qui se referme
                Canvas {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: orb.radius - 30
                    width: 60
                    height: 60
                    property real done: choice.progress
                    onDoneChanged: requestPaint()
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        if (done <= 0)
                            return
                        ctx.strokeStyle = hole.ink
                        ctx.lineWidth = 3
                        ctx.beginPath()
                        ctx.arc(30, 30, 28, -Math.PI / 2, -Math.PI / 2 + done * 2 * Math.PI)
                        ctx.stroke()
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -10
                    cursorShape: Qt.PointingHandCursor
                    onPressed: choice.start()
                    onReleased: choice.stop()
                    onCanceled: choice.stop()
                }
            }
        }
    }
    Text {
        anchors {
            right: parent.left
            rightMargin: hole.radial ? 14 : 28
            bottom: parent.top
            bottomMargin: hole.radial ? 190 : 14
        }
        visible: hole.open
        text: hole.hint
        color: "#9c98b3"
        font { family: "Ubuntu"; pixelSize: 12 }
    }
}
