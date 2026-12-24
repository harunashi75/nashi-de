import QtQuick

// Bouton Nashi, en Calme : un mot. L'encre monte au survol ; le bouton
// principal est souligné de la lumière d'Airi. Pas de pilule, pas de fond.
Rectangle {
    id: button

    property string text: ""
    property string iconName: ""
    property bool primary: false

    signal clicked()

    readonly property bool lit: mouse.containsMouse || activeFocus

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 34

    radius: Theme.radiusControl
    opacity: enabled ? 1 : Theme.disabledOpacity
    color: mouse.pressed ? Theme.veilHoverColor : "transparent"
    border.width: 0

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: button.clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    Behavior on color { ColorAnimation { duration: Theme.motionFast } }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 8

        NIcon {
            anchors.verticalCenter: parent.verticalCenter

            visible: button.iconName !== "" && button.text === ""
            name: button.iconName
            tint: button.lit ? Theme.textColor : Theme.mutedTextColor
            size: 16
        }

        Text {
            id: label

            anchors.verticalCenter: parent.verticalCenter

            text: button.text
            color: button.primary || button.lit ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)

            Behavior on color { ColorAnimation { duration: Theme.motionFast } }
        }
    }

    // Le trait sous le mot : lumière pour le principal, encre pour le focus
    Rectangle {
        anchors.horizontalCenter: row.horizontalCenter
        y: row.y + row.height + 3
        width: label.visible && button.text !== "" ? label.width : row.width
        height: 1
        color: button.primary ? Theme.accentTextColor : Theme.textColor
        opacity: button.primary || button.activeFocus ? 1 : 0

        Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: button.clicked()
    }
}
