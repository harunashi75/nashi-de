pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiEditor

// Chercher, remplacer : une ligne en bas, au centre
Rectangle {
    id: searchBar

    required property EditorView view
    required property EditorBackend backend

    // Quelques mots à montrer dans la fenêtre
    signal said(string text)

    // Résultats de la recherche dans le document courant (recomptés
    // à chaque modification, d'où la longueur dans l'expression)
    readonly property int matches: visible && view && findField.text !== ""
        ? backend.count(view.editor.textDocument, findField.text, caseButton.checked) + 0 * view.editor.length
        : 0
    property bool replaceMode: false

    function toggle(replace) {
        if (visible && !replace) {
            visible = false
            if (view)
                view.focusText()
            return
        }
        visible = true
        replaceMode = replace || replaceMode
        if (view && view.editor.selectedText !== "" && !/[\n\u2029]/.test(view.editor.selectedText))
            findField.text = view.editor.selectedText
        if (replace) {
            replaceField.forceActiveFocus()
        } else {
            findField.forceActiveFocus()
            findField.selectAll()
        }
    }

    // stay : en tapant, on reste sur l'occurrence déjà trouvée
    function findNext(backward, stay) {
        if (!view || findField.text === "")
            return
        const edit = view.editor
        const from = backward || stay ? edit.selectionStart : edit.selectionEnd
        const found = backend.find(edit.textDocument, findField.text, from, backward, caseButton.checked)
        if (found.start < 0)
            return
        edit.select(found.start, found.end)
    }

    function selectionMatches() {
        const edit = view.editor
        const selected = edit.selectedText
        return caseButton.checked ? selected === findField.text
            : selected.toLowerCase() === findField.text.toLowerCase()
    }

    function replaceOne() {
        if (!view || findField.text === "")
            return
        if (selectionMatches()) {
            const edit = view.editor
            const start = edit.selectionStart
            edit.remove(start, edit.selectionEnd)
            edit.insert(start, replaceField.text)
            edit.select(start + replaceField.text.length, start + replaceField.text.length)
        }
        findNext(false)
    }

    function replaceAll() {
        if (!view || findField.text === "")
            return
        const count = backend.replaceAll(view.editor.textDocument, findField.text, replaceField.text, caseButton.checked)
        said(count === 0 ? qsTr("Aucune occurrence.") : qsTr("%n occurrence(s) remplacée(s).", "", count))
    }

    visible: false
    height: searchColumn.implicitHeight + 20
    radius: Theme.radiusMenu
    color: Theme.panelColor
    border.color: Theme.lineColor

    ColumnLayout {
        id: searchColumn

        anchors { fill: parent; leftMargin: 14; rightMargin: 14; topMargin: 10; bottomMargin: 10 }
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            EditorField {
                id: findField

                Layout.fillWidth: true
                hint: qsTr("cherche")
                onAccepted: searchBar.findNext(false)
                onTextChanged: if (text !== "" && searchBar.visible) searchBar.findNext(false, true)
                Keys.onEscapePressed: searchBar.toggle(false)
                Keys.onTabPressed: if (searchBar.replaceMode) replaceField.forceActiveFocus()
            }
            Text {
                visible: findField.text !== ""
                text: searchBar.matches === 0 ? qsTr("rien") : String(searchBar.matches)
                color: searchBar.matches === 0 ? Theme.dangerColor : Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }
            EditorWord {
                id: caseButton

                property bool checked: false
                text: qsTr("Aa")
                on: checked
                Accessible.name: qsTr("Respecter la casse")
                onClicked: checked = !checked
            }
            EditorWord { text: "↑"; Accessible.name: qsTr("Précédent"); onClicked: searchBar.findNext(true) }
            EditorWord { text: "↓"; Accessible.name: qsTr("Suivant"); onClicked: searchBar.findNext(false) }
            EditorWord {
                text: qsTr("remplace")
                on: searchBar.replaceMode
                onClicked: searchBar.replaceMode = !searchBar.replaceMode
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: searchBar.replaceMode
            spacing: 14

            EditorField {
                id: replaceField

                Layout.fillWidth: true
                hint: qsTr("remplace par")
                onAccepted: searchBar.replaceOne()
                Keys.onEscapePressed: searchBar.toggle(false)
            }
            EditorWord { text: qsTr("celle-ci"); Accessible.name: qsTr("Remplacer"); onClicked: searchBar.replaceOne() }
            EditorWord { text: qsTr("toutes"); Accessible.name: qsTr("Tout remplacer"); onClicked: searchBar.replaceAll() }
        }
    }
}
