import QtQuick
import QtQuick.Controls

// Champ de saisie Nashi : pilule arrondie, liseré d'accent quand il a
// le focus (maquette : .library-search, #dock-search:focus-within).
TextField {
    id: field

    implicitHeight: 40
    leftPadding: 14
    rightPadding: 14

    color: Theme.textColor
    placeholderTextColor: Theme.subtleTextColor
    selectionColor: Theme.accentColor
    selectedTextColor: "white"
    font.pixelSize: 13

    background: Rectangle {
        radius: 14

        color: Theme.panelCardColor

        border.width: field.activeFocus ? 2 : 1
        border.color: field.activeFocus
            ? Theme.accentColor
            : Theme.hairlineColor

        Behavior on border.color {
            ColorAnimation {
                duration: Theme.motionFast
            }
        }
    }
}
