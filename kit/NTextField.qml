import QtQuick
import QtQuick.Controls

// Champ de saisie, en Calme : un trait sous le texte, qui s'éclaire
// quand on écrit (comme la ligne d'intention).
TextField {
    id: field

    property bool inCard: false

    implicitHeight: 38
    opacity: enabled ? 1 : Theme.disabledOpacity
    leftPadding: 2
    rightPadding: 2

    color: Theme.textColor
    placeholderTextColor: Theme.subtleTextColor
    selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
    selectedTextColor: Theme.textColor
    font.pixelSize: Theme.scaled(14)

    background: Item {
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 2
            height: 1
            color: field.activeFocus ? Theme.mutedTextColor : Theme.trackColor

            Behavior on color { ColorAnimation { duration: Theme.motionNormal } }
        }
    }
}
