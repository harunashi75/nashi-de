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
        Theme.surfaceColor
    readonly property color cardHover:
        Theme.surfaceHoverColor

    Layout.fillWidth: true
    Layout.preferredHeight: 84

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Theme.hairlineColor

    property string themeMode: "auto"

    signal cycleThemeRequested()

    radius: Theme.radiusMedium

    color: themeMouse.containsMouse ? root.cardHover : root.cardBase

    border.width: 0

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
