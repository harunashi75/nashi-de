pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

// Longue liste de choix { id, label } avec recherche : langues,
// dispositions de clavier, fuseaux horaires
ColumnLayout {
    id: list

    property var choices: []
    property string currentId: ""
    property string placeholder: ""

    signal chosen(string id)

    spacing: 8

    // Minuscules sans accents : « francais » trouve « français »
    function simplify(text) {
        return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "")
    }

    readonly property var filtered: {
        const query = simplify(search.text.trim())
        if (query === "")
            return choices
        return choices.filter(choice => simplify(choice.label + " " + choice.id).includes(query))
    }

    // Garder le choix en vue à l'ouverture de l'étape
    function showCurrent() {
        const index = filtered.findIndex(choice => choice.id === currentId)
        if (index >= 0)
            view.positionViewAtIndex(index, ListView.Center)
    }

    NTextField {
        id: search

        Layout.fillWidth: true
        placeholderText: list.placeholder
        Accessible.name: list.placeholder
        onTextChanged: view.positionViewAtBeginning()
        Keys.onDownPressed: view.forceActiveFocus()
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 180
        radius: Theme.radiusMedium
        color: Theme.cardColor
        clip: true

        ListView {
            id: view

            anchors.fill: parent
            anchors.margins: 6
            model: list.filtered
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds
            keyNavigationEnabled: true
            currentIndex: list.filtered.findIndex(choice => choice.id === list.currentId)
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle {
                id: row

                required property var modelData
                required property int index
                readonly property bool selected: modelData.id === list.currentId

                width: ListView.view.width
                height: 36
                radius: Theme.radiusMenuItem
                color: selected ? Theme.accentColor
                    : hover.hovered ? Theme.surfaceHoverColor : "transparent"

                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.label
                Accessible.checkable: true
                Accessible.checked: selected

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    verticalAlignment: Text.AlignVCenter
                    textFormat: Text.PlainText
                    text: row.modelData.label
                    color: row.selected ? Theme.inkColor : Theme.textColor
                    font.pixelSize: 13
                    font.weight: row.selected ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }

                HoverHandler { id: hover }
                TapHandler { onTapped: list.chosen(row.modelData.id) }
            }

            Keys.onReturnPressed: {
                if (currentIndex >= 0)
                    list.chosen(list.filtered[currentIndex].id)
            }
            Keys.onUpPressed: {
                if (currentIndex <= 0)
                    search.forceActiveFocus()
                else
                    list.chosen(list.filtered[currentIndex - 1].id)
            }
            Keys.onDownPressed: {
                if (currentIndex < count - 1)
                    list.chosen(list.filtered[currentIndex + 1].id)
            }

            Text {
                anchors.centerIn: parent
                visible: view.count === 0
                text: qsTr("Aucun résultat")
                color: Theme.mutedTextColor
                font.pixelSize: 13
            }
        }
    }
}
