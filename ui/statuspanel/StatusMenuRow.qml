import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Ligne du menu d'alimentation (éteindre, redémarrer, quitter).
Rectangle {
    id: menuRow

    property string label: ""
    property string icon: ""

    signal activated()

    Layout.fillWidth: true
    Layout.preferredHeight: 48

    radius: Theme.radiusSmall

    opacity: enabled ? 1 : 0.4

    color: rowMouse.containsMouse && enabled
        ? Theme.panelCardHoverColor
        : Theme.panelCardColor

    border.color: Theme.hairlineColor
    border.width: 1

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 18
        anchors.verticalCenter: parent.verticalCenter

        spacing: 12

        NIcon {
            anchors.verticalCenter: parent.verticalCenter

            name: menuRow.icon
            tint: Theme.mutedTextColor
            size: 18
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter

            text: menuRow.label

            color: Theme.textColor
            font.pixelSize: 13
            font.weight: Font.Medium
        }
    }

    MouseArea {
        id: rowMouse

        anchors.fill: parent

        enabled: menuRow.enabled
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: menuRow.activated()
    }
}
