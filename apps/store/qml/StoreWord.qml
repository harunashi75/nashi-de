import QtQuick
import NashiKit

// Un mot qui agit, avec son trait : « tout mettre à jour », « plus tard »
Text {
    id: word

    property bool primary: false

    signal clicked()

    textFormat: Text.PlainText
    color: Theme.textColor
    font.pixelSize: Theme.scaled(17)
    font.weight: Font.Light

    Rectangle {
        y: parent.height
        width: parent.width
        height: 1
        color: press.lit || word.primary ? Theme.accentColor : Theme.lineColor
    }
    NPress {
        id: press
        onClicked: word.clicked()
    }
}
