import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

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
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property bool focusEnabled: false
    readonly property bool active: focusEnabled

    radius: 22

    color: focusMouse.containsMouse ? root.cardHover : root.cardBase

    border.color: root.active
        ? Qt.rgba(1, 1, 1, 0.35)
        : hairlineColor

    border.width: 1

    // État actif : tuile en dégradé d'accent, texte blanc (maquette).
    Gradient {
        id: activeGradient

        orientation: Gradient.Horizontal

        GradientStop {
            position: 0
            color: root.accentColor
        }

        GradientStop {
            position: 1
            color: Qt.lighter(root.accentColor, 1.3)
        }
    }

    gradient: root.active ? activeGradient : null

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 16

        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            text: "Focus"

            color: root.active ? "white" : root.textColor

            font.pixelSize: 14
            font.bold: true
        }

        Text {
            text:
                root.focusEnabled
                    ? "Activé"
                    : "Désactivé"

            color: root.active
                ? Qt.rgba(1, 1, 1, 0.88)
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