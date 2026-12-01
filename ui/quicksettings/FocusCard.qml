import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        Theme.surfaceColor
    readonly property color cardHover:
        Theme.surfaceHoverColor

    Layout.fillWidth: true
    Layout.preferredHeight: 84

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Theme.hairlineColor

    property bool focusEnabled: false
    readonly property bool active: focusEnabled

    radius: Theme.radiusMedium

    color: root.active
        ? root.accentColor
        : focusMouse.containsMouse ? root.cardHover : root.cardBase

    border.width: 0

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 16

        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            text: "Focus"

            color: root.active ? Theme.inkColor : root.textColor

            font.pixelSize: 14
            font.bold: true
        }

        Text {
            text:
                root.focusEnabled
                    ? "Activé"
                    : "Désactivé"

            color: root.active
                ? Qt.rgba(33 / 255, 24 / 255, 61 / 255, 0.72)
                : root.mutedColor

            font.pixelSize: 11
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