pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

ComboBox {
    id: combo

    property string selectedId: ""
    property string placeholder: ""
    signal chosen(string id)

    width: 240
    textRole: "label"
    valueRole: "id"
    displayText: currentIndex < 0 ? placeholder : currentText

    palette.button: Theme.surfaceColor
    palette.buttonText: Theme.textColor
    palette.base: Theme.cardColor
    palette.text: Theme.textColor

    background: Rectangle {
        implicitHeight: 38
        radius: 16
        color: combo.hovered ? Theme.surfaceHoverColor : Theme.controlColor
        border.width: combo.visualFocus ? 2 : 0
        border.color: Theme.accentColor
    }

    contentItem: Text {
        leftPadding: combo.mirrored ? 1 : 12
        rightPadding: combo.mirrored ? 12 : 1
        text: combo.displayText
        font: combo.font
        color: combo.palette.buttonText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    delegate: ItemDelegate {
        id: option

        required property var model
        required property int index

        width: ListView.view.width
        text: model[combo.textRole]
        font.weight: combo.currentIndex === index ? Font.DemiBold : Font.Normal
        highlighted: combo.highlightedIndex === index
        hoverEnabled: combo.hoverEnabled

        contentItem: Text {
            text: option.text
            font: option.font
            color: option.highlighted ? combo.palette.highlightedText : combo.palette.text
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    function syncIndex() {
        currentIndex = indexOfValue(selectedId)
    }

    Component.onCompleted: syncIndex()
    onModelChanged: syncIndex()
    onSelectedIdChanged: syncIndex()
    onActivated: index => {
        const id = valueAt(index)
        syncIndex()
        if (id !== selectedId)
            chosen(id)
    }
}
