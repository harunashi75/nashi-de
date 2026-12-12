import QtQuick

import NashiKit

// Bouton à maintenir : pour ce qui ne se rattrape pas. La jauge se remplit
// tant qu'on appuie (souris, doigt, Espace ou Entrée) ; relâcher annule.
Rectangle {
    id: button

    property string text: ""
    property int duration: 1600
    property real held: 0
    property bool pressing: false

    signal triggered()

    implicitWidth: label.implicitWidth + 56
    implicitHeight: 48
    radius: height / 2
    color: Qt.alpha(Theme.dangerColor, 0.18)
    border.width: activeFocus ? 2 : 1
    border.color: Theme.dangerColor
    activeFocusOnTab: true
    scale: pressing ? 0.98 : 1

    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: button.triggered()

    onVisibleChanged: {
        pressing = false
        held = 0
    }
    onActiveFocusChanged: if (!activeFocus) pressing = false

    NumberAnimation on held {
        id: fill
        running: false
    }
    onPressingChanged: {
        fill.stop()
        fill.from = held
        fill.to = pressing ? 1 : 0
        fill.duration = pressing ? duration * (1 - held) : 200
        fill.start()
    }
    onHeldChanged: {
        if (held >= 1 && pressing) {
            pressing = false
            held = 0
            fill.stop()
            triggered()
        }
    }

    Rectangle {
        width: Math.max(height, parent.width * button.held)
        height: parent.height
        radius: parent.radius
        color: Theme.dangerColor
        visible: button.held > 0
    }

    Text {
        id: label

        anchors.centerIn: parent
        text: button.text
        color: button.held > 0.5 ? Theme.inkColor : Theme.textColor
        font.pixelSize: 14
        font.weight: Font.DemiBold
    }

    TapHandler {
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onPressedChanged: button.pressing = pressed
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    Keys.onPressed: event => {
        if (!event.isAutoRepeat && [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter].includes(event.key)) {
            button.pressing = true
            event.accepted = true
        }
    }
    Keys.onReleased: event => {
        if (!event.isAutoRepeat && [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter].includes(event.key))
            button.pressing = false
    }
}
