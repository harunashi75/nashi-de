import QtQuick
import QtQuick.Layouts

import NashiUI
import NashiKit

// Tuile « Apparence » : affiche le mode (clair / sombre / auto)
// et le fait tourner au clic. Même taille que les autres tuiles.
Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    Layout.fillWidth: true
    Layout.preferredHeight: 84

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property string themeMode: "auto"

    signal cycleThemeRequested()

    radius: 22

    color: themeMouse.containsMouse ? root.cardHover : root.cardBase

    border.color: hairlineColor
    border.width: 1

    Behavior on color {
        ColorAnimation {
            duration: 140 * Theme.motionScale
        }
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            text: {
                if (root.themeMode === "dark")
                    return "Sombre"

                if (root.themeMode === "light")
                    return "Clair"

                return "Auto"
            }

            color: root.textColor

            font.pixelSize: 14
            font.weight: Font.DemiBold
        }

        Text {
            text: "Apparence"

            color: root.mutedColor
            font.pixelSize: 11
        }
    }

    NIcon {
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter

        name: root.themeMode === "dark"
            ? "weather-clear-night-symbolic"
            : root.themeMode === "light"
                ? "weather-clear-symbolic"
                : "contrast-symbolic"

        tint: root.mutedColor
        size: 20
    }

    MouseArea {
        id: themeMouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: root.cycleThemeRequested()
    }
}
