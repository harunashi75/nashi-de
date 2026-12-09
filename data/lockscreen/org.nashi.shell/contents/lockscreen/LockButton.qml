import QtQuick

// Bouton de l'écran de verrouillage : couleurs fixes de Nashi Vision.
// NIcon.qml et ses icônes sont copiés de kit/ à l'installation.
Rectangle {
    id: button

    property string label: ""
    property string iconName: ""
    property bool iconOnly: false

    signal clicked()

    implicitWidth: content.implicitWidth + 56
    implicitHeight: 44
    radius: height / 2
    color: mouse.containsMouse ? "#2e2a3f" : iconOnly ? "transparent" : "#23202f"
    opacity: enabled ? 1 : 0.6
    border.width: activeFocus ? 2 : 0
    border.color: "#c5b5ff"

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
            tint: button.iconOnly ? "#b7b2cc" : "#f3f0ff"
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: !button.iconOnly
            text: button.label
            color: "#f3f0ff"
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
