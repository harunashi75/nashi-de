import QtQuick
import NashiUI
import NashiKit

// Widget horloge du bureau (en haut à gauche, comme la maquette).
Rectangle {
    id: root

    property color textColor: "#33253c"
    property color mutedColor: "#705e76"
    property color glassColor: Qt.rgba(1, 1, 1, 0.55)
    property color borderColor: Qt.rgba(1, 1, 1, 0.9)

    implicitWidth: 224
    implicitHeight: 118

    radius: 30

    color: glassColor
    border.color: borderColor
    border.width: 1

    property date now: new Date()

    Timer {
        interval: 1000
        running: true
        repeat: true

        onTriggered: root.now = new Date()
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 22
        anchors.verticalCenter: parent.verticalCenter

        spacing: 4

        Text {
            text: "MAINTENANT"

            color: root.mutedColor
            font.pixelSize: 11
            font.weight: Font.DemiBold
            font.letterSpacing: 1.4
        }

        Text {
            text: Qt.formatTime(root.now, "hh:mm")

            color: root.textColor
            font.pixelSize: 40
            font.weight: Font.Bold
            font.letterSpacing: -1
        }

        Text {
            text: {
                const d = Qt.locale("fr_FR").toString(
                    root.now, "dddd d MMMM"
                )
                return d.charAt(0).toUpperCase() + d.slice(1)
            }

            color: root.mutedColor
            font.pixelSize: 13
        }
    }
}
