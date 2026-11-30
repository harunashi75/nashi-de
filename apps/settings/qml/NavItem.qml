import QtQuick

import NashiKit

// Entrée de la navigation (maquette : .s-item) : surlignée en accent
// quand sa page est affichée.
Rectangle {
    id: item

    property string text: ""
    property string iconName: ""
    property bool selected: false

    signal clicked()

    implicitHeight: 42

    radius: 14

    color: selected
        ? Theme.accentSoftColor
        : mouse.containsMouse
            ? Theme.cardColor
            : "transparent"

    Behavior on color {
        ColorAnimation {
            duration: Theme.motionFast
        }
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter

        spacing: 11

        NIcon {
            anchors.verticalCenter: parent.verticalCenter

            name: item.iconName
            tint: item.selected || mouse.containsMouse
                ? Theme.accentColor
                : Theme.mutedTextColor
            size: 17
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter

            text: item.text
            color: item.selected ? Theme.accentColor : Theme.textColor
            font.pixelSize: 13
            font.weight: item.selected ? Font.DemiBold : Font.Normal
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
