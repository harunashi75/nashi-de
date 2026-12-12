import QtQuick
import QtQuick.Controls

// Champ de saisie Nashi : pilule arrondie, liseré d'accent quand il a
// le focus (maquette : .library-search, #dock-search:focus-within).
TextField {
    id: field

    property bool inCard: false

    implicitHeight: 40
    opacity: enabled ? 1 : Theme.disabledOpacity
    leftPadding: 16
    rightPadding: 16

    color: Theme.textColor
    placeholderTextColor: inCard ? Theme.mutedTextColor : Theme.subtleTextColor
    selectionColor: Theme.accentColor
    selectedTextColor: Theme.inkColor
    font.pixelSize: 13

    background: Rectangle {
        radius: height / 2

        color: field.inCard ? Theme.controlColor : Theme.veilColor

        border.width: field.activeFocus ? 2 : 1
        border.color: field.inCard
            ? (field.activeFocus ? Theme.accentTextColor : Theme.withAlpha(Theme.textColor, 0.54))
            : field.activeFocus ? Theme.accentColor : Theme.outlineColor

        Behavior on border.color {
            ColorAnimation {
                duration: Theme.motionFast
            }
        }
    }
}
