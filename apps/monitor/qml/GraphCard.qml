import QtQuick
import QtQuick.Layouts
import NashiKit

// Un graphe dans sa carte : légende en haut, échelle à droite
NCard {
    id: card

    property string title
    property string scale
    property alias graph: graph
    property int graphHeight: 160
    property string span

    spacing: 8

    RowLayout {
        Layout.fillWidth: true

        Text {
            Layout.fillWidth: true
            text: card.title
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }

        Text {
            text: card.scale
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
    }

    Graph {
        id: graph

        Layout.fillWidth: true
        Layout.preferredHeight: card.graphHeight
    }

    RowLayout {
        Layout.fillWidth: true

        Text {
            Layout.fillWidth: true
            text: card.span
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontCaption
        }

        Text {
            text: "0"
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontCaption
        }
    }
}
