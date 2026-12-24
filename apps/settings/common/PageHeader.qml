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
            color: rootHover.hovered ? Theme.mutedTextColor : Theme.subtleTextColor
            font.pixelSize: 30
            font.weight: Font.Light
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Tous les réglages")
            Behavior on color { ColorAnimation { duration: Theme.motionNormal } }

            HoverHandler { id: rootHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: header.Window.window.navigate("home") }
        }
        Text {
            visible: !header.home
            height: root.height
            verticalAlignment: Text.AlignVCenter
            text: "  ›  "
            color: Theme.subtleTextColor
            font.pixelSize: 18
        }
        Text {
            text: header.title
            color: Theme.textColor
            font.pixelSize: 30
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
