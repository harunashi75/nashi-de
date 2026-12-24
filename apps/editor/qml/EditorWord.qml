import QtQuick
import NashiKit

// Un mot qu'on touche : pâle, l'encre au survol
Text {
    id: word

    signal clicked()
    property bool on: false

    color: press.lit || on ? Theme.textColor : Theme.mutedTextColor
    font.pixelSize: Theme.fontSmall

    NPress { id: press; reach: 5; onClicked: word.clicked() }
}
