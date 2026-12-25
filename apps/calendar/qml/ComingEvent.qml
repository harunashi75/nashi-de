import QtQuick
import NashiKit

// Un événement à venir, écrit d'autant plus grand qu'il est proche : l'heure
// à droite de sa colonne, un point de sa couleur, le titre, puis sa note.
Item {
    id: row

    required property var event
    // 0 : aujourd'hui ; 1 : cette semaine ; 2 : plus tard ; -1 : passé
    property int age: 1

    readonly property real size: Theme.scaled(age === 0 ? 23 : age === 1 ? 17 : 14)

    signal activated()

    implicitHeight: texts.implicitHeight + (age === 0 ? 14 : 10)

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: row.activated() }

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: (event.time ? event.time + ", " : "") + event.title
    Accessible.onPressAction: row.activated()
    Keys.onSpacePressed: activated()
    Keys.onReturnPressed: activated()
    Keys.onEnterPressed: activated()

    Rectangle {
        anchors { fill: parent; leftMargin: -8; rightMargin: -8 }
        radius: Theme.radiusSmall
        color: hover.hovered || row.activeFocus ? Theme.veilColor : "transparent"
    }

    Text {
        id: time

        width: Theme.scaled(62)
        anchors.baseline: texts.top
        anchors.baselineOffset: title.baselineOffset
        horizontalAlignment: Text.AlignRight
        textFormat: Text.PlainText
        text: row.event.time || qsTr("jour")
        color: row.age === 0 ? Theme.textColor : Theme.subtleTextColor
        font.pixelSize: row.age === 0 ? Theme.scaled(22) : Theme.scaled(14)
        font.weight: Font.Light
    }
    Rectangle {
        id: dot

        anchors { left: time.right; leftMargin: 18 }
        y: texts.y + title.height / 2 - 3
        width: 7
        height: 7
        radius: 3.5
        color: row.event.color
    }
    Column {
        id: texts

        anchors { left: dot.right; right: parent.right; leftMargin: 16 }
        y: (row.height - height) / 2

        Text {
            id: title

            width: parent.width
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: row.event.title
            color: row.age < 0 ? Theme.mutedTextColor : Theme.textColor
            font.pixelSize: row.size
            font.weight: row.age === 2 || row.age < 0 ? Font.Normal : Font.Light
        }
        Text {
            width: parent.width
            visible: text !== ""
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
            text: row.event.note || ""
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
    }
}
