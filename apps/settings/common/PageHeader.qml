import QtQuick
import QtQuick.Layouts
import QtQuick.Window

import NashiKit

// En haut d'une page, en Calme (comme Lieux) : le fil en grand,
// « Réglages › Son », puis une phrase. « Réglages » ramène à la liste.
ColumnLayout {
    id: header

    property string title: ""
    property string subtitle: ""
    // La liste de tous les réglages : pas de fil, juste son nom
    property bool home: false

    Layout.fillWidth: true
    Layout.bottomMargin: 18

    spacing: 4

    Flow {
        Layout.fillWidth: true
        spacing: 0

        Text {
            id: root

            visible: !header.home
            text: qsTr("Réglages")
            color: rootPress.lit ? Theme.mutedTextColor : Theme.subtleTextColor
            font.pixelSize: Theme.scaled(30)
            font.weight: Font.Light
            Behavior on color { ColorAnimation { duration: Theme.motionNormal } }

            NPress {
                id: rootPress
                name: qsTr("Tous les réglages")
                onClicked: header.Window.window.navigate("home")
            }
        }
        Text {
            visible: !header.home
            height: root.height
            verticalAlignment: Text.AlignVCenter
            text: "  ›  "
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(18)
        }
        Text {
            text: header.title
            color: Theme.textColor
            font.pixelSize: Theme.scaled(30)
            font.weight: Font.Light
        }
    }

    Text {
        Layout.fillWidth: true
        visible: text !== ""
        text: header.subtitle
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontBody
        wrapMode: Text.WordWrap
    }
}
