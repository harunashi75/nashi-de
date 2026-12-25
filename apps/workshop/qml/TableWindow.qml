pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiWorkshop

// Le tableau (design/calme/atelier.html) : un titre, des lignes, rien
// d'autre. On clique une case et on écrit ; Entrée descend, Tab avance, et
// au bout une ligne naît. Les verbes d'une colonne sont sur son titre.
// Tout se garde seul.
NWindow {
    id: window

    property url initialDocument
    // Sans fichier : un tableau neuf de ce nom
    property string initialName: ""

    readonly property var openItems: table.onDisk ? [table.url] : []
    property string notice: ""
    // « filtre rare » : seules les lignes qui le contiennent
    property string filter: ""
    readonly property int matching: {
        table.revision
        if (filter === "")
            return table.count
        let found = 0
        for (let row = 0; row < table.count; ++row)
            found += matches(table.shownRow(row))
        return found
    }

    function matches(cells) {
        let wanted = TextFold.fold(filter)
        if (wanted.length > 2 && wanted.endsWith("s"))
            wanted = wanted.slice(0, -1)
        return wanted === "" || cells.some(cell => TextFold.fold(cell).includes(wanted))
    }

    onActiveChanged: {
        if (active)
            TableRemote.activated(table)
    }
    readonly property int columnWidth: Math.max(150, Math.min(260,
        Math.floor((Math.min(width - 96, 860) - 40) / Math.max(1, table.columns.length))))
    readonly property int tableWidth: columnWidth * table.columns.length + 40

    title: table.name
    width: 900
    height: 660
    visible: true

    onClosing: {
        title_.commit()
        table.flush()
    }

    function say(text) {
        notice = text
        dismiss.restart()
    }

    // Où était la vue avant que le tableau soit reconstruit ; -1 : rien à rendre
    property real place: -1

    function restorePlace() {
        if (place < 0)
            return
        const from = place
        place = -1
        list.forceLayout()
        list.contentY = list.originY + from
        list.forceLayout()
        list.returnToBounds()
    }

    Connections {
        target: table

        function onModelAboutToBeReset() {
            if (window.place < 0)
                window.place = Math.max(0, list.contentY - list.originY)
        }
        function onModelReset() { Qt.callLater(window.restorePlace) }
    }

    // Sous un filtre, les lignes cachées se sautent (« step » : le sens)
    function focusCell(row, column, step = 1) {
        while (filter !== "" && row >= 0 && row < table.count && !matches(table.shownRow(row)))
            row += step
        if (row < 0 || row >= table.count)
            return
        restorePlace()
        list.positionViewAtIndex(row, ListView.Contain)
        list.forceLayout()
        list.itemAtIndex(row)?.focusCell(column)
    }

    function undo() {
        if (!table.undo())
            say(qsTr("Rien à annuler."))
    }

    function sayGone(what) {
        say(qsTr("%1 · Ctrl+Z pour annuler").arg(what))
    }

    TableDocument {
        id: table

        onExported: (name, error) => window.say(error !== "" ? error : qsTr("%1 créé à côté").arg(name))
    }

    // Ce que la ligne demande à ce tableau
    Connections {
        target: TableRemote

        function onAsked(asked, verb, value) {
            if (asked !== table)
                return
            window.requestActivate()
            if (verb === "sort") {
                const column = Number(value)
                table.sortBy(column)
                window.say(qsTr("Trié par %1 · Ctrl+Z pour annuler").arg(table.columns[column]))
            } else if (verb === "column") {
                if (!table.addColumn(value))
                    window.say(qsTr("Pas plus de 26 colonnes."))
            } else if (verb === "filter") {
                window.filter = value
            } else if (verb === "export") {
                window.say(qsTr("Export en cours…"))
                table.exportAs(value)
            } else if (verb === "undo") {
                window.undo()
            }
        }
    }

    Component.onCompleted: {
        if (initialDocument.toString() === "")
            table.create(initialName)
        else if (!table.open(initialDocument))
            failed.visible = true
        TableRemote.activated(table)
        if (!table.onDisk && !failed.visible)
            Qt.callLater(window.focusCell, 0, 0)
    }

    Timer {
        id: dismiss
        interval: 5000
        onTriggered: window.notice = ""
    }

    Shortcut {
        sequence: "Escape"
        enabled: window.filter !== "" && !verbs.shown
        onActivated: window.filter = ""
    }

    Shortcut {
        sequences: [StandardKey.Undo]
        onActivated: window.undo()
    }

    // « nom · dossier · état », comme l'Éditeur
    titleComponent: Component {
        Item {
            Text {
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width)
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
                font.pixelSize: Theme.scaled(13)
                color: table.state === TableDocument.Failed || table.state === TableDocument.ChangedElsewhere
                    ? Theme.dangerColor : Theme.subtleTextColor
                text: {
                    let state = qsTr("gardé")
                    if (table.readOnly)
                        state = qsTr("trop grand : lecture seule")
                    else if (table.state === TableDocument.Writing)
                        state = "…"
                    else if (table.state === TableDocument.Failed)
                        state = qsTr("non enregistré")
                    else if (table.state === TableDocument.ChangedElsewhere)
                        state = qsTr("modifié ailleurs : rouvre-le")
                    else if (!table.onDisk)
                        state = qsTr("nouveau")
                    return table.name + " · " + table.folder + " · " + state
                }
            }
        }
    }

    Text {
        id: failed

        anchors.centerIn: parent
        visible: false
        text: qsTr("Ce tableau ne se lit pas.")
        color: Theme.mutedTextColor
    }

    Item {
        id: surface

        anchors.fill: parent
        visible: !failed.visible

        HoverHandler { id: surfaceHover }

        Flickable {
            id: across

            anchors {
                fill: parent
                leftMargin: 24
                rightMargin: 24
                bottomMargin: 40
            }
            contentWidth: Math.max(width, window.tableWidth)
            contentHeight: height
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            ListView {
                id: list

                x: Math.max(0, (across.width - window.tableWidth) / 2)
                width: window.tableWidth
                height: across.height
                model: table
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                reuseItems: false
                ScrollBar.vertical: NScrollBar {}

                header: Column {
                    width: list.width
                    topPadding: 28
                    spacing: 4

                    TextInput {
                        id: heading

                        width: parent.width
                        text: table.name
                        readOnly: table.readOnly
                        color: Theme.textColor
                        selectionColor: Theme.withAlpha(Theme.accentColor, 0.3)
                        selectedTextColor: Theme.textColor
                        font.pixelSize: Theme.scaled(34)
                        font.weight: Font.Light
                        clip: true
                        Accessible.name: qsTr("Nom du tableau")

                        onEditingFinished: title_.commit()
                        onAccepted: window.focusCell(0, 0)
                        onTextEdited: title_.pending = text

                        Connections {
                            target: table
                            function onPathChanged() { heading.text = table.name }
                        }
                    }

                    Text {
                        text: {
                            if (window.filter !== "")
                                return qsTr("%1 sur %2 · « %3 » · Échap").arg(window.matching).arg(table.count).arg(window.filter)
                            return table.count === 1 ? qsTr("1 ligne") : qsTr("%1 lignes").arg(table.count)
                        }
                        color: Theme.mutedTextColor
                        bottomPadding: 22
                    }

                    Row {
                        Repeater {
                            model: table.columns

                            delegate: Item {
                                id: columnHead

                                required property string modelData
                                required property int index
                                property bool renaming: false

                                width: window.columnWidth
                                height: 34

                                function rename() {
                                    renaming = true
                                    columnName.text = modelData
                                    columnName.forceActiveFocus()
                                    columnName.selectAll()
                                }

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width - 16
                                    visible: !columnHead.renaming
                                    horizontalAlignment: (table.revision, table.numeric(columnHead.index))
                                        ? Text.AlignRight : Text.AlignLeft
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    text: columnHead.modelData.toUpperCase()
                                    color: headHover.hovered ? Theme.textColor : Theme.mutedTextColor
                                    font.pixelSize: Theme.scaled(12)
                                    font.letterSpacing: 2
                                }

                                TextInput {
                                    id: columnName

                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width - 16
                                    visible: columnHead.renaming
                                    color: Theme.textColor
                                    selectionColor: Theme.withAlpha(Theme.accentColor, 0.3)
                                    selectedTextColor: Theme.textColor
                                    font.pixelSize: Theme.scaled(13)
                                    clip: true
                                    // Le nouveau nom reconstruit les titres : à la toute fin
                                    onEditingFinished: {
                                        if (!columnHead.renaming)
                                            return
                                        columnHead.renaming = false
                                        Qt.callLater(table.renameColumn, columnHead.index, text)
                                    }
                                    Keys.onEscapePressed: {
                                        columnHead.renaming = false
                                        focus = false
                                    }
                                }

                                HoverHandler { id: headHover }
                                TapHandler {
                                    enabled: !table.readOnly && !columnHead.renaming
                                    onTapped: {
                                        const point = columnHead.mapToItem(surface, 0, columnHead.height)
                                        verbs.column = columnHead.index
                                        verbs.head = columnHead
                                        verbs.showAt(point.x, point.y)
                                    }
                                }
                                Accessible.role: Accessible.ColumnHeader
                                Accessible.name: modelData
                            }
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Theme.lineColor
                    }
                }

                delegate: Item {
                    id: line

                    required property int index
                    required property var raw
                    required property var shown

                    width: list.width
                    visible: window.filter === "" || window.matches(shown)
                    height: visible ? 44 : 0

                    // Au clavier, ce qu'on tape remplace la case
                    function focusCell(column) {
                        const input = cells.itemAt(column)?.input
                        input?.forceActiveFocus()
                        input?.selectAll()
                    }

                    HoverHandler { id: lineHover }

                    Row {
                        anchors.fill: parent

                        Repeater {
                            id: cells

                            model: table.columns.length

                            delegate: Item {
                                id: cell

                                required property int index
                                property alias input: input
                                readonly property string raw: line.raw[index] ?? ""
                                readonly property string shown: line.shown[index] ?? ""
                                readonly property bool numeric: (table.revision, table.numeric(index))
                                readonly property string rarity: {
                                    const word = shown.trim().toLowerCase()
                                    return ["commun", "rare", "épique", "légendaire"].includes(word) ? word : ""
                                }

                                width: window.columnWidth
                                height: line.height

                                // En cours de saisie, le calcul ; sinon son résultat
                                function sync() {
                                    const wanted = input.activeFocus ? raw : shown
                                    if (input.text !== wanted)
                                        input.text = wanted
                                }
                                onRawChanged: sync()
                                onShownChanged: sync()
                                Component.onCompleted: sync()

                                // La rareté : un point, pas un fond coloré
                                Rectangle {
                                    id: dot

                                    visible: cell.rarity !== "" && !input.activeFocus
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 6
                                    height: 6
                                    radius: 3
                                    color: cell.rarity === "rare" ? "#6f9fd8"
                                        : cell.rarity === "épique" ? Theme.accentColor
                                        : cell.rarity === "légendaire" ? Theme.warmColor
                                        : Theme.subtleTextColor
                                }

                                TextInput {
                                    id: input

                                    anchors.verticalCenter: parent.verticalCenter
                                    x: dot.visible ? 15 : 0
                                    width: parent.width - 16 - x
                                    horizontalAlignment: cell.numeric ? TextInput.AlignRight : TextInput.AlignLeft
                                    readOnly: table.readOnly
                                    color: Theme.textColor
                                    selectionColor: Theme.withAlpha(Theme.accentColor, 0.3)
                                    selectedTextColor: Theme.textColor
                                    selectByMouse: true
                                    clip: true
                                    Accessible.name: table.columns[cell.index] ?? ""

                                    onActiveFocusChanged: {
                                        cell.sync()
                                        if (activeFocus)
                                            list.positionViewAtIndex(line.index, ListView.Contain)
                                        else
                                            cursorPosition = 0
                                    }
                                    onTextEdited: table.set(line.index, cell.index, text)

                                    function next() {
                                        if (cell.index + 1 < table.columns.length)
                                            window.focusCell(line.index, cell.index + 1)
                                        else
                                            down(0)
                                    }
                                    // Sous la dernière ligne, une nouvelle
                                    function down(column) {
                                        let row = line.index + 1
                                        while (row < table.count && window.filter !== "" && !window.matches(table.shownRow(row)))
                                            ++row
                                        // Une ligne neuve doit se voir : le filtre tombe
                                        if (row >= table.count) {
                                            window.filter = ""
                                            row = table.count
                                            table.addRow()
                                        }
                                        window.focusCell(row, column)
                                    }

                                    Keys.onPressed: event => {
                                        event.accepted = true
                                        if (event.matches(StandardKey.Undo))
                                            window.undo()
                                        else if (event.matches(StandardKey.Paste)) {
                                            if (!table.paste(line.index, cell.index, TableClipboard.text()))
                                                input.paste()
                                            else
                                                window.say(qsTr("Collé · Ctrl+Z pour annuler"))
                                        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                                            down(cell.index)
                                        else if (event.key === Qt.Key_Tab)
                                            next()
                                        else if (event.key === Qt.Key_Down)
                                            window.focusCell(line.index + 1, cell.index)
                                        else if (event.key === Qt.Key_Up)
                                            window.focusCell(line.index - 1, cell.index, -1)
                                        else if (event.key === Qt.Key_Escape)
                                            surface.forceActiveFocus()
                                        else
                                            event.accepted = false
                                    }
                                }

                                TapHandler {
                                    onTapped: {
                                        if (input.activeFocus)
                                            return
                                        input.forceActiveFocus()
                                        input.cursorPosition = input.length
                                    }
                                }
                            }
                        }

                        AbstractButton {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 40
                            opacity: lineHover.hovered && !table.readOnly ? 1 : 0
                            enabled: opacity > 0
                            focusPolicy: Qt.NoFocus
                            Accessible.name: qsTr("Retirer la ligne")
                            onClicked: {
                                const name = line.shown[0] ?? ""
                                window.sayGone(name !== "" ? qsTr("« %1 » retirée").arg(name) : qsTr("Ligne retirée"))
                                Qt.callLater(table.removeRow, line.index)
                            }
                            contentItem: Text {
                                text: "×"
                                horizontalAlignment: Text.AlignRight
                                color: parent.hovered ? Theme.textColor : Theme.subtleTextColor
                            }
                            background: null
                        }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: cells.count > 0 && line.activeFocusItemInside ? Theme.accentColor : Theme.lineColor
                        opacity: line.activeFocusItemInside ? 0.6 : 1
                    }

                    readonly property bool activeFocusItemInside: {
                        let item = window.activeFocusItem
                        while (item && item !== line)
                            item = item.parent
                        return item === line
                    }
                }

                footer: Column {
                    width: list.width
                    topPadding: 8
                    bottomPadding: 24
                    spacing: 16

                    // Sous une colonne de nombres : la somme, pâle
                    Row {
                        Repeater {
                            model: table.columns.length

                            delegate: Text {
                                required property int index
                                // Sous un filtre, la somme de ce qu'on voit
                                readonly property string sum: {
                                    table.revision
                                    const all = table.total(index)
                                    if (all === "" || window.filter === "")
                                        return all
                                    let visible = 0
                                    for (let row = 0; row < table.count; ++row) {
                                        const cells = table.shownRow(row)
                                        if (window.matches(cells))
                                            visible += Number(cells[index].trim().replace(",", ".")) || 0
                                    }
                                    return String(Math.round(visible * 100) / 100)
                                }

                                width: window.columnWidth
                                rightPadding: 16
                                horizontalAlignment: Text.AlignRight
                                text: sum !== "" ? qsTr("total %1").arg(sum) : " "
                                color: Theme.subtleTextColor
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }

                    Row {
                        spacing: 22
                        visible: !table.readOnly
                        opacity: surfaceHover.hovered ? 1 : 0

                        Behavior on opacity { NumberAnimation { duration: Theme.motionNormal } }

                        component Word: AbstractButton {
                            id: word

                            padding: 0
                            Accessible.name: text
                            contentItem: Text {
                                text: word.text
                                color: word.hovered || word.visualFocus ? Theme.textColor : Theme.subtleTextColor
                                font.pixelSize: Theme.fontSmall
                            }
                            background: null
                        }

                        Word {
                            text: qsTr("+ ligne")
                            onClicked: {
                                window.filter = ""
                                table.addRow()
                                Qt.callLater(window.focusCell, table.count - 1, 0)
                            }
                        }
                        Word {
                            text: qsTr("+ colonne")
                            onClicked: {
                                if (!table.addColumn(""))
                                    window.say(qsTr("Pas plus de 26 colonnes."))
                            }
                        }
                    }
                }
            }
        }

        NVerbs {
            id: verbs

            property int column: 0
            property Item head: null

            words: [qsTr("trie"), qsTr("renomme"), qsTr("supprime")]
            onChosen: word => {
                const at = words.indexOf(word)
                const name = table.columns[column]
                if (at === 0) {
                    table.sortBy(column)
                    window.say(qsTr("Trié par %1 · Ctrl+Z pour annuler").arg(name))
                } else if (at === 1) {
                    head?.rename()
                } else if (table.removeColumn(column)) {
                    window.sayGone(qsTr("Colonne « %1 » supprimée").arg(name))
                } else {
                    window.say(qsTr("Il faut garder une colonne."))
                }
            }
        }

        Text {
            anchors {
                left: parent.left
                bottom: parent.bottom
                leftMargin: 24
                bottomMargin: 16
            }
            visible: text !== ""
            textFormat: Text.PlainText
            text: window.notice
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        NCorner {
            anchors {
                right: parent.right
                bottom: parent.bottom
                rightMargin: 24
                bottomMargin: 16
            }
            hovered: surfaceHover.hovered && window.notice === ""
            text: qsTr("Entrée : dessous · Tab : à côté · =a1*2 calcule")
        }
    }

    // Le nom tapé dans le titre : appliqué en quittant le champ
    QtObject {
        id: title_

        property string pending: ""

        function commit() {
            if (pending === "")
                return
            const wanted = pending
            pending = ""
            if (!table.rename(wanted) && wanted.trim() !== table.name)
                window.say(qsTr("Ce nom est déjà pris."))
        }
    }
}
