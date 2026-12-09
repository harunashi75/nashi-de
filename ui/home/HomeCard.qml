import QtQuick
import QtQuick.Window
import NashiUI
import NashiKit

// Carte de « En ce moment » : titre, détail et mot d'action à droite
Rectangle {
    id: card

    property string title: ""
    property string detail: ""
    property string action: ""
    property color actionColor: Theme.accentTextColor

    signal clicked()

    width: parent ? parent.width : 400
    height: Window.height < 900 ? 64 : 76
    radius: 22
    color: mouse.containsMouse ? Theme.surfaceColor : Theme.glass(Theme.withAlpha(Theme.basePanelColor, 0.9))
    border.width: activeFocus ? 2 : 1
    border.color: activeFocus ? Theme.accentTextColor : Theme.borderColor

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: detail !== "" ? title + ", " + detail : title
    Accessible.onPressAction: card.clicked()
    Keys.onReturnPressed: clicked()
    Keys.onSpacePressed: clicked()

    Column {
        anchors {
            left: parent.left
            right: actionText.left
            leftMargin: 22
            rightMargin: 16
            verticalCenter: parent.verticalCenter
        }
        spacing: 3

        Text {
            width: parent.width
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: card.title
            color: Theme.textColor
            font.pixelSize: 17
        }
        Text {
            width: parent.width
            visible: text !== ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: card.detail
            color: Theme.mutedTextColor
            font.pixelSize: 13
        }
    }

    Text {
        id: actionText
        anchors { right: parent.right; rightMargin: 22; verticalCenter: parent.verticalCenter }
        text: card.action
        color: card.actionColor
        font.pixelSize: 14
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: card.clicked()
    }
}
