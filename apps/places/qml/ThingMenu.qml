pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Le clic droit : le nom de la chose, puis ses verbes
Popup {
    id: menu

    property var thing: null
    property var words: []

    // « thing » nul : le fond, sans rien de visé
    signal chosen(string word, var thing)

    function show(thing, words, x, y, source) {
        this.thing = thing
        this.words = words
        const at = source.mapToItem(parent, x, y)
        this.x = Math.min(at.x, parent.width - width - 8)
        this.y = Math.min(at.y, parent.height - implicitHeight - 8)
        open()
    }

    width: 220
    padding: 8
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.lineColor
    }

    contentItem: Column {
        spacing: 0

        Text {
            width: parent.width
            leftPadding: 8
            rightPadding: 8
            bottomPadding: 6
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            text: menu.thing ? menu.thing.name : qsTr("ici")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }

        Repeater {
            model: menu.words

            delegate: NMenuItem {
                required property string modelData

                width: parent.width
                text: modelData
                onClicked: {
                    menu.close()
                    menu.chosen(modelData, menu.thing)
                }
            }
        }
    }
}
