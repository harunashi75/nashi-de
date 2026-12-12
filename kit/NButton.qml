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

    radius: Theme.radiusControl
    opacity: enabled ? 1 : Theme.disabledOpacity
    border.width: activeFocus ? 2 : primary ? 0 : 1
    border.color: primary || activeFocus ? Theme.textColor : Theme.outlineColor

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: button.clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    color: primary
        ? (mouse.pressed
            ? Qt.darker(Theme.accentColor, 1.12)
            : mouse.containsMouse
                ? Qt.lighter(Theme.accentColor, 1.08)
                : Theme.accentColor)
        // Une bulle au contour d’accent
        : (mouse.containsMouse ? Theme.veilHoverColor : Theme.veilColor)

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
            color: button.primary ? Theme.inkColor : Theme.textColor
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
