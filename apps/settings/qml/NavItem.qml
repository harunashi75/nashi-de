import QtQuick

import NashiKit

// Entrée de la navigation (maquette Nashi DE 1.1 : .side button) :
// pilule transparente, pleine d'accent quand sa page est affichée.
Rectangle {
    id: item

    property string text: ""
    property bool selected: false

    signal clicked()

    implicitHeight: 42

    radius: height / 2

    color: selected
        ? Theme.accentColor
        : mouse.containsMouse
            ? Theme.surfaceColor
            : "transparent"

    Behavior on color {
        ColorAnimation {
            duration: Theme.motionFast
        }
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.verticalCenter

        spacing: 11

        Text {
            anchors.verticalCenter: parent.verticalCenter

            text: item.text
            color: item.selected ? Theme.inkColor : Theme.textColor
            font.pixelSize: 14
        }
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: item.clicked()
    }
}
