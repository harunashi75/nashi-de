import QtQuick
import QtQuick.Layouts
import NashiKit

// Un événement dans le panneau du jour ou l'agenda (maquette : .cal-item)
Rectangle {
    id: row

    required property var event

    signal activated()

    implicitHeight: texts.implicitHeight + 20
    radius: 15
    color: Theme.panelColor
    border.width: activeFocus || mouse.containsMouse ? 1 : 0
    border.color: Theme.accentColor

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: event.title
    Accessible.onPressAction: row.activated()
    Keys.onSpacePressed: activated()
    Keys.onReturnPressed: activated()
    Keys.onEnterPressed: activated()

    Rectangle {
        x: 10
        anchors.verticalCenter: parent.verticalCenter
        width: 8
        height: 30
        radius: 4
        color: row.event.color
    }

    ColumnLayout {
        id: texts

        anchors {
            left: parent.left
            right: parent.right
            leftMargin: 26
            rightMargin: 10
            verticalCenter: parent.verticalCenter
        }
        spacing: 3

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: row.event.title
            color: Theme.textColor
            font.pixelSize: 13
            font.bold: true
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: (row.event.time || qsTr("Toute la journée")) + (row.event.note ? " · " + row.event.note : "")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: row.activated()
    }
}
