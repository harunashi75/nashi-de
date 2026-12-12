import QtQuick
import QtQuick.Layouts

import NashiKit

// Titre et sous-titre d'une page, au centre du ciel
ColumnLayout {
    property string title: ""
    property string subtitle: ""

    Layout.fillWidth: true
    Layout.bottomMargin: 10

    spacing: 4

    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        text: parent.title
        color: Theme.textColor
        font.pixelSize: 34
        font.weight: Font.Light
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        visible: text !== ""
        text: parent.subtitle
        color: Theme.mutedTextColor
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }
}
