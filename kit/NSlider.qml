import QtQuick
import QtQuick.Controls

// Curseur, en Calme : un trait, la part faite à l'encre, et un point.
Slider {
    id: control

    property color accent: Theme.textColor
    property color trackColor: Theme.trackColor

    implicitHeight: 24
    opacity: enabled ? 1 : Theme.disabledOpacity

    background: Item {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: 1

        Rectangle {
            anchors.fill: parent
            color: control.trackColor
        }
        Rectangle {
            width: control.visualPosition * parent.width
            height: 1
            color: control.accent
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.pressed || control.hovered ? 11 : 9
        height: width
        radius: width / 2
        color: control.accent
        border.width: control.visualFocus ? 1 : 0
        border.color: Theme.accentTextColor

        Behavior on width { NumberAnimation { duration: Theme.motionFast } }
    }
}
