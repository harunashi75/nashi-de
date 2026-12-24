import QtQuick
import NashiKit

// Un champ sans cadre, avec un mot pâle tant qu'il est vide
TextInput {
    property string hint: ""

    clip: true
    color: Theme.textColor
    selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
    selectedTextColor: Theme.textColor
    font.pixelSize: Theme.scaled(13)
    selectByMouse: true
    Accessible.name: hint

    Text {
        anchors.verticalCenter: parent.verticalCenter
        visible: parent.text === ""
        text: parent.hint
        color: Theme.subtleTextColor
        font: parent.font
    }
}
