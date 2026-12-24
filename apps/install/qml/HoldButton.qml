import QtQuick

import NashiKit

// À maintenir, pour ce qui ne se rattrape pas. En Calme : un mot à l'encre,
// et sous lui un trait rouge qui se dessine tant qu'on appuie (souris, doigt,
// Espace ou Entrée) ; relâcher le fait repartir.
Item {
    id: button

    property string text: ""
    property int duration: 1600
    property real held: 0
    property bool pressing: false

    signal triggered()

    implicitWidth: label.implicitWidth
    implicitHeight: label.implicitHeight + 8
    activeFocusOnTab: true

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

    Text {
        id: label

        text: button.text
        color: Theme.textColor
        font.pixelSize: Theme.scaled(15)
        font.underline: button.activeFocus && button.held === 0
    }

    // Le trait qui se dessine
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width * button.held
        height: 1
        color: Theme.dangerColor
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
