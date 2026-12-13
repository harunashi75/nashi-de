import QtQuick

// Pour ce qui ne se défait pas : un cercle qu'on maintient jusqu'à ce que
// l'anneau se referme. Au clavier : Entrée maintenue.
Item {
    id: hold

    property string text: ""
    property real progress: 0
    property int duration: 1200

    signal held()

    implicitWidth: 92
    implicitHeight: 92
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text

    readonly property bool pressing: enabled && (area.pressed || key)
    property bool key: false

    onPressingChanged: {
        if (pressing) {
            fill.restart()
        } else {
            fill.stop()
            progress = 0
        }
    }

    Keys.onPressed: event => {
        if (!event.isAutoRepeat && (event.key === Qt.Key_Return || event.key === Qt.Key_Space)) {
            key = true
            event.accepted = true
        }
    }
    Keys.onReleased: event => {
        if (!event.isAutoRepeat)
            key = false
    }
    onActiveFocusChanged: if (!activeFocus) key = false

    NumberAnimation {
        id: fill
        target: hold
        property: "progress"
        from: 0
        to: 1
        duration: hold.duration
        onFinished: {
            hold.key = false
            hold.progress = 0
            hold.held()
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        opacity: hold.enabled ? 1 : Theme.disabledOpacity
        color: Theme.withAlpha(Theme.dangerColor, area.containsMouse ? 0.22 : 0.12)
        border.width: hold.activeFocus ? 3 : 1
        border.color: Theme.dangerColor
    }

    onProgressChanged: ring.requestPaint()

    Canvas {
        id: ring

        anchors.fill: parent
        anchors.margins: -8

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            if (hold.progress <= 0)
                return
            ctx.strokeStyle = Theme.dangerColor
            ctx.lineWidth = 4
            ctx.beginPath()
            ctx.arc(width / 2, height / 2, width / 2 - 3, -Math.PI / 2, -Math.PI / 2 + hold.progress * 2 * Math.PI)
            ctx.stroke()
        }
    }

    Text {
        anchors.centerIn: parent
        width: parent.width - 12
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: hold.text
        color: Theme.textColor
        font.pixelSize: 13
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
    }
}
