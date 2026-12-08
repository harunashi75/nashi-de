import QtQuick

// Bouton de l'écran de verrouillage : couleurs fixes de la maquette.
// NIcon.qml et ses icônes sont copiés de kit/ à l'installation.
Rectangle {
    id: button

    property string label: ""
    property string glyph: ""
    property string iconName: ""
    property bool iconOnly: false
    property bool primary: false

    signal clicked()

    implicitWidth: content.implicitWidth + 56
    implicitHeight: 44
    radius: iconOnly ? height / 2 : 17
    color: primary ? (mouse.containsMouse ? "#c6baff" : "#b7a8ff")
        : (mouse.containsMouse ? "#40ffffff" : "#25ffffff")
    opacity: enabled ? 1 : 0.6
    border.width: activeFocus ? 2 : 0
    border.color: primary ? "#ffffff" : "#b7a8ff"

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
            tint: "#ffffff"
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: text !== ""
            text: button.iconOnly ? button.glyph : button.label
            color: button.primary ? "#21183d" : "#ffffff"
            font { pixelSize: 14; weight: button.primary ? Font.DemiBold : Font.Normal }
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
