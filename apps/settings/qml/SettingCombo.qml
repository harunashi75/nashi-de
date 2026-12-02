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
