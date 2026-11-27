import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    Layout.fillWidth: true
    Layout.preferredHeight: 76

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property bool focusEnabled: false

    radius: 13

    color:
        focusEnabled
            ? Qt.rgba(
                accentColor.r,
                accentColor.g,
                accentColor.b,
                0.16
            )
            : focusMouse.containsMouse
                ? Qt.rgba(0.5, 0.5, 0.5, 0.13)
                : Qt.rgba(0.5, 0.5, 0.5, 0.08)

    border.color:
        focusEnabled
            ? Qt.rgba(
                accentColor.r,
                accentColor.g,
                accentColor.b,
                0.35
            )
            : hairlineColor

    border.width: 1

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 13

        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            text: "◉  Focus"

            color: root.textColor

            font.pixelSize: 14
            font.bold: true
        }

        Text {
            text:
                root.focusEnabled
                    ? "On"
                    : "Off"

            color:
                root.focusEnabled
                    ? root.accentColor
                    : root.mutedColor

            font.pixelSize: 10
        }
    }

    MouseArea {
        id: focusMouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: {
            root.focusEnabled = !root.focusEnabled
        }
    }
}