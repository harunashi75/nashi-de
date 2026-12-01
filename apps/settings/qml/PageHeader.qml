import QtQuick
import QtQuick.Layouts

import NashiKit

// Titre et sous-titre d'une page
ColumnLayout {
    property string title: ""
    property string subtitle: ""

    Layout.fillWidth: true
    Layout.bottomMargin: 6

    spacing: 4

    Text {
        text: parent.title
        color: Theme.textColor
        font.pixelSize: 27
        font.weight: Font.Bold
        font.letterSpacing: -1
    }

    Text {
        Layout.fillWidth: true

        visible: text !== ""
        text: parent.subtitle
        color: Theme.mutedTextColor
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }
}
