import QtQuick
import NashiKit

// Un événement, en Calme : un point de sa couleur, l'heure en pâle, le titre
// à l'encre ; la note dessous, plus pâle encore. Un voile au survol.
Item {
    id: row

    required property var event

    signal activated()

    implicitHeight: texts.implicitHeight + 16

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: event.title
    Accessible.onPressAction: row.activated()
    Keys.onSpacePressed: activated()
    Keys.onReturnPressed: activated()
    Keys.onEnterPressed: activated()

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: row.activated() }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: -8
        anchors.rightMargin: -8
        radius: Theme.radiusSmall
        color: hover.hovered || row.activeFocus ? Theme.veilColor : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    Rectangle {
        x: 0
        y: 8 + (title.height - height) / 2
        width: 6
        height: 6
        radius: 3
        color: row.event.color
    }

    Column {
        id: texts

        anchors { left: parent.left; right: parent.right; leftMargin: 16; top: parent.top; topMargin: 8 }
        spacing: 2

        Row {
            id: title

            width: parent.width
            spacing: 8

            Text {
                id: time

                textFormat: Text.PlainText
                text: row.event.time || qsTr("toute la journée")
                color: Theme.subtleTextColor
                font.pixelSize: Theme.scaled(14)
            }
            Text {
                width: parent.width - time.width - parent.spacing
                textFormat: Text.PlainText
                text: row.event.title
                color: Theme.textColor
                font.pixelSize: Theme.scaled(14)
                wrapMode: Text.Wrap
            }
        }

        Text {
            width: parent.width
            visible: text !== ""
            textFormat: Text.PlainText
            text: row.event.note || ""
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }
    }
}
