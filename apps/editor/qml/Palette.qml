pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Palette unique, comme dans VS Code : Ctrl+P pour un fichier (« : »
// pour une ligne), Ctrl+Maj+P ou « > » pour une commande.
Popup {
    id: palette

    // "files", "commands" ou "languages"
    property string mode: "files"
    // { label, detail, hint, run } pour chaque mode
    property var fileItems: []
    property var commandItems: []
    property var languageItems: []
    property var searchItems: []
    readonly property var items: mode === "commands" ? commandItems
        : mode === "languages" ? languageItems : mode === "search" ? searchItems : fileItems
    property var results: []

    signal lineRequested(int line)
    signal searchRequested(string query)

    function openIn(newMode, text) {
        mode = newMode
        searchItems = []
        field.text = text ?? ""
        open()
        if (newMode === "search" && field.text !== "")
            searchRequested(field.text)
        field.selectAll()
    }

    // Correspondance floue : les lettres dans l'ordre, les débuts de mot
    // et les suites comptent davantage. -1 si aucune.
    function score(text, query) {
        const t = text.toLowerCase()
        let at = 0
        let total = 0
        let run = 0
        for (const c of query) {
            const found = t.indexOf(c, at)
            if (found < 0)
                return -1
            run = found === at ? run + 1 : 0
            total += 1 + run * 2 + (found === 0 || "/ .-_".includes(t[found - 1]) ? 4 : 0)
            at = found + 1
        }
        return total - t.length * 0.01
    }

    function refilter() {
        const query = field.text.trim().toLowerCase()
        if (palette.mode === "files" && query.startsWith(":")) {
            palette.results = []
            return
        }
        if (palette.mode === "search") {
            palette.results = palette.items
            return
        }
        if (query === "") {
            palette.results = palette.items.slice(0, 60)
            return
        }
        const scored = []
        for (const item of palette.items) {
            const value = palette.score(item.label + (item.detail ? " " + item.detail : ""), query.replace(/\s+/g, ""))
            if (value >= 0)
                scored.push({ item: item, value: value })
        }
        scored.sort((a, b) => b.value - a.value)
        palette.results = scored.slice(0, 60).map(entry => entry.item)
    }

    function accept() {
        const text = field.text.trim()
        if (mode === "files" && text.startsWith(":")) {
            const line = parseInt(text.slice(1))
            close()
            if (line > 0)
                lineRequested(line)
            return
        }
        const item = results[list.currentIndex]
        if (!item)
            return
        close()
        Qt.callLater(item.run)
    }

    Timer {
        id: searchDelay

        interval: 250
        onTriggered: palette.searchRequested(field.text)
    }

    onItemsChanged: {
        refilter()
        list.currentIndex = 0
    }
    onModeChanged: refilter()
    parent: Overlay.overlay
    x: Math.round((parent.width - width) / 2)
    y: 56
    width: Math.min(560, parent.width - 40)
    padding: 8
    modal: true
    dim: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: {
        field.forceActiveFocus()
        refilter()
    }

    background: Rectangle {
        radius: Theme.radiusMedium
        color: Theme.panelColor
        border.color: Theme.withAlpha(Theme.textColor, 0.12)
    }

    contentItem: ColumnLayout {
        spacing: 6

        NTextField {
            id: field

            Layout.fillWidth: true
            implicitHeight: 38
            inCard: true
            placeholderText: palette.mode === "commands" ? qsTr("Commande…")
                : palette.mode === "languages" ? qsTr("Langage du fichier…")
                : palette.mode === "search" ? qsTr("Rechercher dans le projet…")
                : qsTr("Aller au fichier…   (> commandes · : ligne)")
            Accessible.name: qsTr("Palette")
            onTextChanged: {
                if (palette.mode === "files" && text.startsWith(">")) {
                    palette.mode = "commands"
                    text = text.slice(1)
                    return
                }
                if (palette.mode === "search") {
                    searchDelay.restart()
                    return
                }
                palette.refilter()
                list.currentIndex = 0
            }
            onAccepted: palette.accept()
            Keys.onDownPressed: list.currentIndex = Math.min(list.currentIndex + 1, list.count - 1)
            Keys.onUpPressed: list.currentIndex = Math.max(list.currentIndex - 1, 0)
        }

        ListView {
            id: list

            Layout.fillWidth: true
            implicitHeight: Math.min(count * 32, 320)
            visible: count > 0
            clip: true
            currentIndex: 0
            boundsBehavior: Flickable.StopAtBounds
            model: palette.results
            ScrollBar.vertical: NScrollBar {}

            delegate: Rectangle {
                id: row

                required property var modelData
                required property int index

                width: ListView.view.width
                height: 32
                radius: 10
                color: ListView.isCurrentItem ? Theme.accentSoftColor
                    : rowMouse.containsMouse ? Theme.surfaceColor : "transparent"

                MouseArea {
                    id: rowMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        list.currentIndex = row.index
                        palette.accept()
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 10

                    Text {
                        Layout.maximumWidth: row.width * 0.62
                        textFormat: Text.PlainText
                        text: row.modelData.label
                        color: Theme.textColor
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.modelData.detail ?? ""
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideLeft
                    }
                    Text {
                        visible: (row.modelData.hint ?? "") !== ""
                        text: row.modelData.hint ?? ""
                        color: Theme.subtleTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }
        }

        Text {
            Layout.leftMargin: 8
            visible: list.count === 0 && !(palette.mode === "files" && field.text.startsWith(":"))
            text: palette.mode === "search" && field.text === "" ? qsTr("Tape pour chercher dans tous les fichiers du dossier.") : qsTr("Aucun résultat")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        Text {
            Layout.leftMargin: 8
            visible: palette.mode === "files" && field.text.startsWith(":")
            text: qsTr("Entrée pour aller à la ligne %1").arg(parseInt(field.text.slice(1)) || "…")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
    }
}
