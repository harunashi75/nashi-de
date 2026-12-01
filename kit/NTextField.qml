import QtQuick
import QtQuick.Controls

// Champ de saisie Nashi : pilule arrondie, liseré d'accent quand il a
// le focus (maquette : .library-search, #dock-search:focus-within).
TextField {
    id: field

    implicitHeight: 40
    leftPadding: 16
    rightPadding: 16

    color: Theme.textColor
    placeholderTextColor: Theme.subtleTextColor
    selectionColor: Theme.accentColor
    selectedTextColor: Theme.inkColor
    font.pixelSize: 13

    background: Rectangle {
        radius: height / 2

        color: Theme.surfaceColor

        border.width: field.activeFocus ? 2 : 0
        border.color: Theme.accentColor

        Behavior on border.color {
            ColorAnimation {
                duration: Theme.motionFast
            }
        }
    }
}
