import QtQuick
import NashiKit

// Un chiffre et son intitulé
Column {
    id: stat

    property string label
    property string value
    property bool large: false

    spacing: 1

    Text {
        text: stat.label
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
    }

    Text {
        width: stat.width
        textFormat: Text.PlainText
        text: stat.value
        color: Theme.textColor
        font.pixelSize: stat.large ? 22 : Theme.fontBody
        font.features: ({ tnum: 1 })
        elide: Text.ElideRight
    }
}
