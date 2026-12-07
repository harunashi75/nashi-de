import QtQuick
import QtQuick.Layouts

import NashiKit

// Étape de l'installateur : titre, sous-titre, puis le contenu, qui
// prend la hauteur restante (les longues listes défilent elles-mêmes)
ColumnLayout {
    id: page

    property string title: ""
    property string subtitle: ""
    default property alias content: column.data

    spacing: 4

    Text {
        Layout.fillWidth: true
        text: page.title
        color: Theme.textColor
        font.pixelSize: Theme.fontTitle
        font.weight: Font.Bold
        font.letterSpacing: -1
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        visible: text !== ""
        text: page.subtitle
        color: Theme.mutedTextColor
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    ColumnLayout {
        id: column

        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.topMargin: 12
        spacing: 10
    }
}
