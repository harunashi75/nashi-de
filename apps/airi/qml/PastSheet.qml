import QtQuick
import NashiKit

// Une conversation passée : son titre, ce qui s'y est dit en dernier, le jour.
// Au survol, les verbes prennent la place du jour.
Item {
    id: sheet

    property string title
    property string excerpt
    property string when

    readonly property bool open: hover.hovered || Theme.within(Window.activeFocusItem, sheet)

    signal opened()
    signal renameRequested()
    signal deleteRequested()

    implicitHeight: name.height + 4 + said.height + 6 + day.height

    Rectangle {
        anchors.fill: parent
        anchors.margins: -10
        radius: Theme.radiusSmall
        color: sheet.open ? Theme.veilColor : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }
    HoverHandler { id: hover }

    Text {
        id: name

        width: parent.width
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: sheet.title
        color: Theme.textColor
        font.pixelSize: Theme.scaled(17)
        font.weight: Font.Light
        NPress { onClicked: sheet.opened() }
    }
    // Deux lignes, toujours : les feuilles restent alignées
    Item {
        id: said

        y: name.height + 4
        width: parent.width
        height: Math.ceil(metrics.height * 2.3)

        FontMetrics { id: metrics; font: excerpt.font }
        Text {
            id: excerpt

            width: parent.width
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            lineHeight: 1.15
            text: sheet.excerpt
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        TapHandler { onTapped: sheet.opened() }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    Text {
        id: day

        anchors.bottom: parent.bottom
        opacity: sheet.open ? 0 : 1
        text: sheet.when !== "" ? sheet.when : " "
        color: Theme.subtleTextColor
        font.pixelSize: Theme.fontCaption
    }
    Row {
        anchors.bottom: parent.bottom
        opacity: sheet.open ? 1 : 0
        spacing: 16

        Text {
            text: qsTr("renomme")
            color: renamePress.lit ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
            NPress { id: renamePress; name: parent.text + " " + sheet.title; onClicked: sheet.renameRequested() }
        }
        Text {
            text: qsTr("supprime")
            color: deletePress.lit ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
            NPress { id: deletePress; name: parent.text + " " + sheet.title; onClicked: sheet.deleteRequested() }
        }
    }
}
