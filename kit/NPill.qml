import QtQuick
import QtQuick.Controls

// Bulle au contour d'accent (maquette Orbite) : un choix, une idée
Button {
    id: pill

    property bool selected: false

    implicitHeight: 34
    implicitWidth: label.implicitWidth + 30
    padding: 0
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity

    background: Rectangle {
        radius: height / 2
        color: pill.selected ? Theme.accentColor
            : Theme.withAlpha(Theme.accentColor, pill.hovered ? 0.3 : 0.09)
        border.width: pill.visualFocus ? 2 : 1
        border.color: pill.visualFocus ? Theme.textColor : Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.38 : 0.8)

        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    contentItem: Text {
        id: label

        textFormat: Text.PlainText
        text: pill.text
        color: pill.selected ? Theme.inkColor : Theme.textColor
        font.pixelSize: 13
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
