import QtQuick

// Bouton Nashi : pilule arrondie. `primary` : rempli d'accent.
Rectangle {
    id: button

    property string text: ""
    property string iconName: ""
    property bool primary: false

    signal clicked()

    implicitWidth: row.implicitWidth + 32
    implicitHeight: 38

    radius: 14

    color: primary
        ? (mouse.pressed
            ? Qt.darker(Theme.accentColor, 1.12)
            : mouse.containsMouse
                ? Qt.lighter(Theme.accentColor, 1.08)
                : Theme.accentColor)
        : (mouse.containsMouse
            ? Theme.panelCardHoverColor
            : Theme.panelCardColor)

    border.width: primary ? 0 : 1
    border.color: Theme.hairlineColor

    Behavior on color {
        ColorAnimation {
            duration: Theme.motionFast
        }
    }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 8

        NIcon {
            anchors.verticalCenter: parent.verticalCenter

            visible: button.iconName !== ""
            name: button.iconName
            tint: button.primary ? "white" : Theme.accentColor
            size: 16
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter

            text: button.text
            color: button.primary ? "white" : Theme.textColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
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
