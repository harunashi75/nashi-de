import QtQuick
import QtQuick.Controls

// Un choix, en Calme : un mot ; choisi, il est souligné de lumière
Button {
    id: pill

    property bool selected: false

    implicitHeight: 32
    implicitWidth: label.implicitWidth + 16
    padding: 0
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity

    background: Item {
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4
            width: label.implicitWidth
            height: 1
            color: pill.selected ? Theme.accentTextColor : Theme.textColor
            opacity: pill.selected || pill.visualFocus ? 1 : 0

            Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }
        }
    }

    contentItem: Text {
        id: label

        textFormat: Text.PlainText
        text: pill.text
        color: pill.selected || pill.hovered ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.scaled(14)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }
}
