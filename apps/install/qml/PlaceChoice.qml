import QtQuick
import QtQuick.Layouts
import NashiKit

// Un endroit où s'installer, en mots : le choisi a sa lumière devant
Item {
    id: choice

    property string title: ""
    property string note: ""
    property bool chosen: false
    property bool available: true
    readonly property bool lit: chosen || choiceHover.hovered || activeFocus
    signal picked()

    Layout.alignment: Qt.AlignHCenter
    implicitWidth: choiceLine.implicitWidth
    implicitHeight: 28
    activeFocusOnTab: available

    Accessible.role: Accessible.RadioButton
    Accessible.name: title + " " + note
    Accessible.checkable: true
    Accessible.checked: chosen

    Keys.onSpacePressed: if (available) choice.picked()
    Keys.onReturnPressed: if (available) choice.picked()

    Row {
        id: choiceLine

        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 5
            height: 5
            radius: 2.5
            color: choice.chosen ? Theme.accentTextColor : "transparent"
        }
        Text {
            id: choiceTitle

            textFormat: Text.PlainText
            text: choice.title
            color: !choice.available ? Theme.subtleTextColor
                : choice.lit ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)
            font.underline: choice.activeFocus
        }
        Text {
            anchors.baseline: choiceTitle.baseline
            textFormat: Text.PlainText
            text: choice.note
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
    }

    HoverHandler {
        id: choiceHover
        enabled: choice.available
        cursorShape: Qt.PointingHandCursor
    }
    TapHandler {
        enabled: choice.available
        onTapped: choice.picked()
    }
}
