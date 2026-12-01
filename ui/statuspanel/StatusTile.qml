import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Tuile d'état du panneau : titre, sous-titre et icône.
Rectangle {
    id: tile

    property string title: ""
    property string subtitle: ""
    property string iconName: ""
    property bool accent: false

    Layout.fillWidth: true
    Layout.preferredHeight: 84

    radius: Theme.radiusMedium

    color: Theme.panelCardColor

    border.color: Theme.hairlineColor
    border.width: 1

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: tileIcon.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            width: parent.width

            text: tile.title

            color: Theme.textColor
            font.pixelSize: 14
            font.weight: Font.DemiBold

            elide: Text.ElideRight
        }

        Text {
            width: parent.width

            text: tile.subtitle

            color: Theme.mutedTextColor
            font.pixelSize: 11

            elide: Text.ElideRight
        }
    }

    NIcon {
        id: tileIcon

        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter

        name: tile.iconName
        tint: tile.accent ? Theme.accentColor : Theme.mutedTextColor
        size: 20
    }
}
