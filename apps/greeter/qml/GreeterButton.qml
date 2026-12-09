import QtQuick
import NashiKit

// Bouton de l'écran de connexion : couleurs fixes de Nashi Vision
Rectangle {
    id: button

    property string label: ""
    property string iconName: ""
    property bool iconOnly: false
    property bool selected: false

    signal clicked()

    implicitWidth: content.implicitWidth + 36
    implicitHeight: 40
    radius: height / 2
    color: selected ? "#c5b5ff" : mouse.containsMouse ? "#2e2a3f"
        : iconOnly ? "transparent" : "#23202f"
    opacity: enabled ? 1 : 0.6
    border.width: activeFocus ? 2 : 0
    border.color: selected ? "#ffffff" : "#c5b5ff"

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: button.clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    Row {
        id: content
        anchors.centerIn: parent
        spacing: 8

        NIcon {
            anchors.verticalCenter: parent.verticalCenter
            visible: button.iconName !== ""
            name: button.iconName
            tint: button.selected ? "#1a1530" : button.iconOnly ? "#b7b2cc" : "#f3f0ff"
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: !button.iconOnly
            textFormat: Text.PlainText
            text: button.label
            color: button.selected ? "#1a1530" : "#f3f0ff"
            font { family: "Ubuntu"; pixelSize: 14 }
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: button.clicked()
    }
}
