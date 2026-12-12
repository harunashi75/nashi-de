import QtQuick
import QtQuick.Controls

// Curseur Nashi : une traînée d’étoiles, et un astre qu’on pousse le long.
Slider {
    id: control

    property color accent: Theme.accentColor
    property color trackColor: Theme.withAlpha(Theme.textColor, 0.25)

    implicitHeight: 26
    opacity: enabled ? 1 : Theme.disabledOpacity

    background: Item {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: 8

        Repeater {
            model: Math.max(0, Math.floor(parent.width / 9))

            Rectangle {
                required property int index

                x: index * 9 + 3
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: 3
                radius: 1.5
                color: control.trackColor
            }
        }
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: control.visualPosition * parent.width
            height: 4
            radius: 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: Theme.withAlpha(control.accent, 0) }
                GradientStop { position: 1; color: control.accent }
            }
        }
    }

    handle: Item {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: 22
        height: 22

        Rectangle {
            anchors.centerIn: parent
            width: control.pressed ? 34 : 26
            height: width
            radius: width / 2
            color: Theme.withAlpha(control.accent, 0.28)

            Behavior on width { NumberAnimation { duration: Theme.motionFast } }
        }
        Rectangle {
            anchors.centerIn: parent
            width: 14
            height: 14
            radius: 7
            color: control.accent
            border.width: control.visualFocus ? 2 : 0
            border.color: Theme.textColor
        }
    }
}
