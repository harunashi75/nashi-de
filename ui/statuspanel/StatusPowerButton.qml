import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Bouton d'alimentation du panneau (verrouiller, veille, menu).
Rectangle {
    id: powerButton

    property string label: ""
    property string icon: ""
    property bool highlighted: false

    signal activated()

    Layout.fillWidth: true
    Layout.preferredHeight: 46

    radius: height / 2

    opacity: enabled ? 1 : 0.4

    color: highlighted
        ? Qt.rgba(
            Theme.accentColor.r,
            Theme.accentColor.g,
            Theme.accentColor.b,
            0.18)
        : powerMouse.containsMouse && enabled
            ? Theme.panelCardHoverColor
            : Theme.panelCardColor

    border.color: highlighted ? Theme.accentColor : Theme.hairlineColor
    border.width: 1

    Behavior on color {
        ColorAnimation {
            duration: 120 * Theme.motionScale
        }
    }

    Row {
        anchors.centerIn: parent
        spacing: 6

        NIcon {
            anchors.verticalCenter: parent.verticalCenter

            name: powerButton.icon
            tint: powerButton.highlighted
                ? Theme.accentColor
                : Theme.textColor
            size: 16
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter

            text: powerButton.label

            color: Theme.textColor
            font.pixelSize: 11
            font.weight: Font.Medium
        }
    }

    MouseArea {
        id: powerMouse

        anchors.fill: parent

        enabled: powerButton.enabled
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: powerButton.activated()
    }
}
