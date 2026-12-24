pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

// Longue liste de choix { id, label } avec recherche : langues,
// dispositions de clavier, fuseaux horaires. En Calme : des mots sur le
// papier, le choisi à l'encre après un point de lumière, et une ligne
// soulignée pour chercher.
ColumnLayout {
    id: list

    property var choices: []
    property string currentId: ""
    property string placeholder: ""

    signal chosen(string id)

    spacing: 10

    // Sans accents ni majuscules : « francais » trouve « français »
    readonly property var filtered: {
        const query = TextFold.fold(search.text.trim())
        if (query === "")
            return choices
        return choices.filter(choice => TextFold.fold(choice.label + " " + choice.id).includes(query))
    }

    // Garder le choix en vue à l'ouverture de l'étape
    function showCurrent() {
        const index = filtered.findIndex(choice => choice.id === currentId)
        if (index >= 0)
            view.positionViewAtIndex(index, ListView.Center)
    }

    ListView {
        id: view

        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 150
        clip: true
        model: list.filtered
        spacing: 0
        boundsBehavior: Flickable.StopAtBounds
        keyNavigationEnabled: true
        activeFocusOnTab: true
        Accessible.role: Accessible.List
        Accessible.name: list.placeholder
        // Aux flèches, le choix reste en vue
        onCurrentIndexChanged: if (activeFocus && currentIndex >= 0) positionViewAtIndex(currentIndex, ListView.Contain)
        currentIndex: list.filtered.findIndex(choice => choice.id === list.currentId)
        highlightFollowsCurrentItem: false
        ScrollBar.vertical: NScrollBar {}

        delegate: Item {
            id: row

            required property var modelData
            required property int index
            readonly property bool selected: modelData.id === list.currentId
            readonly property bool lit: selected || hover.hovered

            width: ListView.view.width
            height: 32

            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.label
            Accessible.checkable: true
            Accessible.checked: selected

            Row {
                anchors.centerIn: parent
                spacing: 10

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 5
                    height: 5
                    radius: 2.5
                    color: row.selected ? Theme.accentTextColor : "transparent"
                }
                Text {
                    width: Math.min(implicitWidth, row.width - 60)
                    textFormat: Text.PlainText
                    text: row.modelData.label
                    color: row.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(15)
                    font.underline: row.selected && view.activeFocus
                    elide: Text.ElideRight

                    Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                }
                // Pour garder le mot centré malgré le point devant lui
                Item { width: 5; height: 1 }
            }

            HoverHandler {
                id: hover
                cursorShape: Qt.PointingHandCursor
            }
            TapHandler { onTapped: list.chosen(row.modelData.id) }
        }

        Keys.onReturnPressed: {
            if (currentIndex >= 0)
                list.chosen(list.filtered[currentIndex].id)
        }
        Keys.onUpPressed: {
            if (currentIndex > 0)
                list.chosen(list.filtered[currentIndex - 1].id)
        }
        Keys.onDownPressed: {
            if (currentIndex < count - 1)
                list.chosen(list.filtered[currentIndex + 1].id)
            else
                search.forceActiveFocus()
        }

        Text {
            anchors.centerIn: parent
            visible: view.count === 0
            text: qsTr("Aucun résultat")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(14)
        }
    }

    NTextField {
        id: search

        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: 320
        horizontalAlignment: TextInput.AlignHCenter
        placeholderText: list.placeholder
        Accessible.name: list.placeholder
        onTextChanged: view.positionViewAtBeginning()
        Keys.onUpPressed: view.forceActiveFocus()
    }
}
