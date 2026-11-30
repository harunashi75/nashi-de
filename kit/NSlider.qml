import QtQuick
import QtQuick.Controls

// Curseur Nashi : piste ronde, remplissage en accent, poignée blanche.
Slider {
    id: control

    property color accent: "#d66fa2"
    property color trackColor: Qt.rgba(0.47, 0.33, 0.55, 0.16)

    implicitHeight: 26

    background: Rectangle {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: 8
        radius: 4

        color: control.trackColor

        Rectangle {
            width: control.visualPosition * parent.width
            height: parent.height
            radius: parent.radius

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0
                    color: Qt.lighter(control.accent, 1.25)
                }

                GradientStop {
                    position: 1
                    color: control.accent
                }
            }
        }
    }

    handle: Rectangle {
        x: control.leftPadding
           + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2

        width: 22
        height: 22
        radius: 11

        color: "white"
        border.width: 2
        border.color: control.accent

        scale: control.pressed ? 1.12 : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 120 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }
    }
}
