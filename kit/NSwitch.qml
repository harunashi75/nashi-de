import QtQuick

// Interrupteur Nashi (maquette : .ndl-switch).
//
// N'inverse pas `checked` lui-même : il émet toggled(nouvelleValeur)
// et la source (réglage, objet C++) met à jour la liaison.
//
//   NSwitch {
//       checked: AudioControl.muted
//       onToggled: (value) => AudioControl.setMuted(value)
//   }
Rectangle {
    id: control

    property bool checked: false

    signal toggled(bool value)

    implicitWidth: 42
    implicitHeight: 24

    radius: height / 2

    color: checked
        ? Theme.accentColor
        : Qt.rgba(0.5, 0.5, 0.5, mouse.containsMouse ? 0.32 : 0.25)

    Behavior on color {
        ColorAnimation {
            duration: 200 * Theme.motionScale
        }
    }

    Rectangle {
        width: 18
        height: 18
        radius: 9

        x: control.checked ? control.width - width - 3 : 3
        anchors.verticalCenter: parent.verticalCenter

        color: "white"

        Behavior on x {
            NumberAnimation {
                duration: 200 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: control.toggled(!control.checked)
    }
}
