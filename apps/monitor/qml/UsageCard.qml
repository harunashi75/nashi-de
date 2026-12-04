import QtQuick
import QtQuick.Layouts
import NashiKit

// Carte de la maquette : « CPU · 18 % » et sa barre
NCard {
    id: card

    required property string title
    required property real value
    property string detail: ""

    spacing: 12

    Text {
        text: card.title + " · " + Math.round(card.value) + " %"
        color: Theme.textColor
        font.pixelSize: Theme.fontBody
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 9
        radius: height / 2
        color: Theme.panelColor
        Accessible.role: Accessible.ProgressBar
        Accessible.name: card.title + " " + Math.round(card.value) + " %"

        Rectangle {
            width: parent.width * Math.max(0, Math.min(100, card.value)) / 100
            height: parent.height
            radius: height / 2
            color: Theme.accentColor

            Behavior on width {
                NumberAnimation { duration: Theme.motionNormal }
            }
        }
    }

    Text {
        visible: card.detail !== ""
        text: card.detail
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
    }
}
