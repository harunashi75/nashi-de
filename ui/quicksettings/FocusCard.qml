import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    Layout.fillWidth: true
    Layout.preferredHeight: 76

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property bool focusEnabled: false

    radius: 22

    color:
        focusEnabled
            ? Qt.rgba(
                accentColor.r,
                accentColor.g,
                accentColor.b,
                0.16
            )
            : focusMouse.containsMouse
                ? root.cardHover
                : root.cardBase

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
            text: "Focus"

            color: root.textColor

            font.pixelSize: 14
            font.bold: true
        }

        Text {
            text:
                root.focusEnabled
                    ? "Activé"
                    : "Désactivé"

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