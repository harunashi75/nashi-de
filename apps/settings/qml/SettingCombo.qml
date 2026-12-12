pragma ComponentBehavior: Bound

import QtQuick

import NashiKit

// Un choix parmi quelques-uns : des bulles qu'on touche. Au-delà de quatre,
// ou si les noms sont longs, une liste.
Item {
    id: combo

    property var model: []
    property string selectedId: ""
    property string placeholder: ""
    readonly property int count: model.length
    signal chosen(string id)

    readonly property bool bubbles: model.length > 0 && model.length <= 4
        && model.reduce((n, entry) => n + String(entry.label).length, 0) <= 34

    implicitWidth: bubbles ? row.implicitWidth : 240
    implicitHeight: 38
    width: implicitWidth
    height: implicitHeight
    opacity: enabled ? 1 : Theme.disabledOpacity

    Accessible.role: Accessible.Grouping

    Row {
        id: row

        visible: combo.bubbles
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6

        Repeater {
            model: combo.bubbles ? combo.model : []

            OrbitPill {
                required property var modelData

                text: modelData.label
                selected: modelData.id === combo.selectedId
                Accessible.role: Accessible.RadioButton
                Accessible.checkable: true
                Accessible.checked: selected
                onClicked: {
                    if (!selected)
                        combo.chosen(modelData.id)
                }
            }
        }
    }

    NComboBox {
        id: list

        visible: !combo.bubbles
        anchors.fill: parent
        model: combo.bubbles ? [] : combo.model
        textRole: "label"
        valueRole: "id"
        displayText: currentIndex < 0 ? combo.placeholder : currentText
        Accessible.name: combo.Accessible.name

        function syncIndex() {
            currentIndex = indexOfValue(combo.selectedId)
        }

        Component.onCompleted: syncIndex()
        onModelChanged: syncIndex()
        onActivated: index => {
            const id = valueAt(index)
            syncIndex()
            if (id !== combo.selectedId)
                combo.chosen(id)
        }
    }

    onSelectedIdChanged: list.syncIndex()
}
