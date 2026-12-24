pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiEditor

// Un document ouvert, posé sur le papier (maquette Calme : .code, .ln). Les
// numéros de ligne ne se montrent que sous le pointeur, sauf celui de la
// ligne courante ; la ligne courante porte un voile léger sur toute sa
// largeur. Chaque document garde son historique d'annulation, son curseur et
// son défilement.
Rectangle {
    id: view

    required property EditorBackend backend
    // Vide tant que le document n'a jamais été enregistré
    property string path: ""
    property string untitledName: qsTr("sans-titre") + ".txt"
    property string language: "Texte"
    property string encoding: "UTF-8"
    property bool crlf: false
    // Date du fichier au dernier chargement ou enregistrement
    property double diskTime: -1
    // "" ou "changed" / "deleted" : le fichier a bougé sur le disque
    property string conflict: ""
    property int fontSize: 14
    property bool wrap: false
    property bool showMinimap: false

    readonly property string name: path !== "" ? backend.fileName(path) : untitledName
    readonly property bool dirty: edit.textDocument.modified
    readonly property bool empty: edit.length === 0
    readonly property alias editor: edit
    readonly property var position: backend.lineInfo(edit.textDocument, edit.cursorPosition)
    // Au-delà, pas de coloration pour rester fluide
    readonly property bool large: edit.length > 2000000
    readonly property bool hovered: hover.hovered

    // Clic droit sur une ligne : la fenêtre montre « ligne N » et ses verbes
    signal lineMenuRequested(int line, real x, real y)

    // Le texte de la ligne n, sans son retour
    function lineText(n) {
        const start = backend.lineStart(edit.textDocument, n)
        const count = backend.blockCount(edit.textDocument)
        const end = n < count ? backend.lineStart(edit.textDocument, n + 1) - 1 : edit.length
        return edit.getText(start, end)
    }

    function copyLine(n) {
        const start = edit.selectionStart, end = edit.selectionEnd, cursor = edit.cursorPosition
        const first = backend.lineStart(edit.textDocument, n)
        edit.select(first, first + lineText(n).length)
        edit.copy()
        if (start !== end)
            edit.select(start, end)
        else
            edit.cursorPosition = cursor
    }

    function commentLine(n) {
        edit.cursorPosition = backend.lineStart(edit.textDocument, n)
        toggleComment()
    }

    // Renvoie un message d'erreur, vide si réussi
    function load(filePath) {
        const file = backend.open(filePath)
        if (file.error !== "")
            return file.error
        path = file.path
        language = file.language
        encoding = file.encoding
        crlf = file.crlf
        diskTime = file.modified
        edit.text = file.text
        edit.textDocument.modified = false
        edit.cursorPosition = 0
        conflict = ""
        restorePlace()
        return ""
    }

    // ---- Reprendre où l'on en était ----

    // Rien n'est gardé tant que l'ancienne place n'est pas retrouvée
    property bool placed: true
    property int savedScroll: 0

    function restorePlace() {
        const place = Positions.caret(path)
        placed = place.cursor === undefined
        if (placed)
            return
        // Le fichier a pu raccourcir
        const clamp = n => Math.max(0, Math.min(n, edit.length))
        if (place.start !== place.end) {
            if (place.cursor === place.start)
                edit.select(clamp(place.end), clamp(place.start))
            else
                edit.select(clamp(place.start), clamp(place.end))
        } else {
            edit.cursorPosition = clamp(place.cursor)
        }
        savedScroll = place.scroll
        // Le défilement, une fois le texte mis en page
        scrollBack.restart()
    }

    function rememberPlace() {
        if (placed && path !== "")
            Positions.setCaret(path, edit.selectionStart, edit.selectionEnd, edit.cursorPosition,
                               Math.round(flick.contentY))
    }

    // On va ailleurs : la place gardée ne doit plus s'imposer
    function forgetRestore() {
        scrollBack.stop()
        placed = true
    }

    Timer {
        id: scrollBack
        interval: 100
        onTriggered: {
            flick.contentY = Math.max(0, Math.min(view.savedScroll, flick.contentHeight - flick.height))
            view.placed = true
        }
    }

    Timer {
        id: keepPlace
        interval: 1000
        onTriggered: view.rememberPlace()
    }

    Connections {
        target: edit
        function onCursorPositionChanged() { keepPlace.restart() }
        function onSelectionEndChanged() { keepPlace.restart() }
    }

    Connections {
        target: flick
        function onContentYChanged() { keepPlace.restart() }
    }

    function reload() {
        const cursor = edit.cursorPosition
        const top = flick.contentY
        const error = load(path)
        if (error !== "")
            return error
        forgetRestore()
        edit.cursorPosition = Math.min(cursor, edit.length)
        flick.contentY = Math.min(top, Math.max(0, flick.contentHeight - flick.height))
        return ""
    }

    function saveTo(filePath) {
        const result = backend.save(filePath, edit.text, encoding, crlf)
        if (result.error !== "")
            return result.error
        if (path !== filePath && language === "Texte")
            language = backend.languageFor(filePath)
        path = filePath
        encoding = result.encoding
        diskTime = result.modified
        edit.textDocument.modified = false
        conflict = ""
        return ""
    }

    // Appelé quand la fenêtre reprend le focus
    function checkDisk() {
        if (path === "")
            return
        const time = backend.modifiedTime(path)
        if (time === diskTime)
            return
        if (time < 0)
            conflict = "deleted"
        else if (!dirty)
            reload()
        else
            conflict = "changed"
    }

    function keepMine() {
        // L'enregistrement suivant écrasera la version du disque
        diskTime = backend.modifiedTime(path)
        conflict = ""
    }

    function focusText() {
        edit.forceActiveFocus()
    }

    function select(start, end) {
        edit.select(start, end)
    }

    function goToLine(line) {
        forgetRestore()
        edit.cursorPosition = backend.lineStart(edit.textDocument, line)
        focusText()
    }

    // Ctrl+/ : commente ou décommente les lignes sélectionnées
    readonly property string commentToken: backend.commentToken(language)
    readonly property bool canComment: commentToken !== ""

    function toggleComment() {
        if (!canComment)
            return
        const range = backend.toggleComment(edit.textDocument, edit.selectionStart, edit.selectionEnd, commentToken)
        if (edit.selectionStart !== edit.selectionEnd)
            edit.select(range.start, range.end)
    }

    // Tab : indentation de quatre espaces ; Entrée garde l'indentation
    function handleKey(event) {
        const unit = "    "
        if (event.key === Qt.Key_Slash && (event.modifiers & Qt.ControlModifier)) {
            toggleComment()
            event.accepted = true
        } else if (event.key === Qt.Key_Backtab || (event.key === Qt.Key_Tab && (event.modifiers & Qt.ShiftModifier))) {
            const range = backend.indent(edit.textDocument, edit.selectionStart, edit.selectionEnd, true, unit)
            if (edit.selectionStart !== edit.selectionEnd)
                edit.select(range.start, range.end)
            event.accepted = true
        } else if (event.key === Qt.Key_Tab && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier))) {
            // Sélection sur plusieurs lignes : on décale les lignes
            if (/[\n\u2029]/.test(edit.selectedText)) {
                const range = backend.indent(edit.textDocument, edit.selectionStart, edit.selectionEnd, false, unit)
                edit.select(range.start, range.end)
            } else {
                edit.remove(edit.selectionStart, edit.selectionEnd)
                edit.insert(edit.cursorPosition, unit)
            }
            event.accepted = true
        } else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier))) {
            edit.remove(edit.selectionStart, edit.selectionEnd)
            const before = backend.lineInfo(edit.textDocument, edit.cursorPosition).before
            edit.insert(edit.cursorPosition, "\n" + backend.newLineIndent(before, unit))
            event.accepted = true
        }
    }

    color: "transparent"
    clip: true

    HoverHandler { id: hover }

    // Ligne courante : un voile léger, numéro compris (maquette : .ln.cur)
    Rectangle {
        x: 0
        y: edit.cursorRectangle.y - flick.contentY
        width: parent.width
        height: edit.cursorRectangle.height
        visible: edit.selectionStart === edit.selectionEnd
        color: Theme.withAlpha(Theme.textColor, Theme.darkMode ? 0.045 : 0.05)
    }

    CodeHighlighter {
        document: edit.textDocument
        language: view.language
        dark: Theme.darkMode
        accent: Theme.accentTextColor
        enabled: !view.large
    }

    // Numéros de ligne, transparents tant que le pointeur n'est pas sur le
    // texte (maquette : .ln i)
    Item {
        id: gutter

        readonly property int digits: Math.max(2, String(edit.length >= 0 ? view.backend.blockCount(edit.textDocument) : 0).length)

        width: Math.max(70, digits * numberMetrics.advanceWidth + 30)
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        clip: true

        TextMetrics {
            id: numberMetrics
            font: edit.font
            text: "0"
        }

        Repeater {
            // Relu au défilement, au redimensionnement et à chaque modification
            model: flick.contentY >= -1 && edit.contentHeight >= 0 && edit.length >= 0
                ? view.backend.visibleLines(edit.textDocument, flick.contentY - edit.topPadding, flick.height)
                : []

            delegate: Text {
                required property var modelData

                x: 0
                width: gutter.width - 22
                y: modelData.y + edit.topPadding - flick.contentY
                height: modelData.height
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignTop
                text: modelData.number
                font: edit.font
                color: modelData.number === view.position.line ? Theme.mutedTextColor
                    : view.hovered ? Theme.subtleTextColor : "transparent"
                Behavior on color { ColorAnimation { duration: Theme.motionNormal } }
            }
        }
    }


    // Minicarte : le document vu de loin, on y saisit la zone visible
    Item {
        id: minimap

        readonly property var lines: visible && edit.length >= 0 && edit.length >= 0
            ? view.backend.minimap(edit.textDocument, 4000) : []
        readonly property real rowHeight: Math.min(2, height / Math.max(1, lines.length / 2))
        readonly property real mapHeight: lines.length / 2 * rowHeight

        visible: view.showMinimap
        width: visible ? 84 : 0
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        onLinesChanged: canvas.requestPaint()
        onHeightChanged: canvas.requestPaint()

        Canvas {
            id: canvas

            anchors.fill: parent
            anchors.leftMargin: 6
            renderTarget: Canvas.FramebufferObject
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.fillStyle = Theme.withAlpha(Theme.textColor, 0.38)
                const data = minimap.lines
                const h = Math.max(1, minimap.rowHeight * 0.65)
                for (let i = 0; i < data.length; i += 2) {
                    if (data[i + 1] > 0)
                        ctx.fillRect(Math.min(40, data[i]) * 0.6, (i / 2) * minimap.rowHeight, Math.max(1, data[i + 1] * 0.6), h)
                }
            }
            Connections {
                target: Theme
                function onDarkModeChanged() { canvas.requestPaint() }
            }
        }

        // Zone visible
        Rectangle {
            visible: flick.contentHeight > flick.height
            y: flick.contentHeight > 0 ? flick.contentY / flick.contentHeight * minimap.mapHeight : 0
            width: parent.width
            height: Math.max(8, flick.height / Math.max(1, flick.contentHeight) * minimap.mapHeight)
            color: Theme.withAlpha(Theme.textColor, mapMouse.containsMouse || mapMouse.pressed ? 0.14 : 0.08)
        }

        MouseArea {
            id: mapMouse

            function jump(y) {
                const target = y / Math.max(1, minimap.mapHeight) * flick.contentHeight - flick.height / 2
                flick.contentY = Math.max(0, Math.min(target, flick.contentHeight - flick.height))
            }

            anchors.fill: parent
            hoverEnabled: true
            onPressed: mouse => jump(mouse.y)
            onPositionChanged: mouse => { if (pressed) jump(mouse.y) }
        }
    }

    Flickable {
        id: flick

        anchors.left: gutter.right
        anchors.right: minimap.visible ? minimap.left : parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: NScrollBar {}
        ScrollBar.horizontal: NScrollBar {}

        TextArea.flickable: TextArea {
            id: edit

            topPadding: 20
            bottomPadding: 14
            leftPadding: 4
            rightPadding: 16
            background: null
            textFormat: TextEdit.PlainText
            wrapMode: view.wrap ? TextEdit.WrapAtWordBoundaryOrAnywhere : TextEdit.NoWrap
            selectByMouse: true
            persistentSelection: true
            color: Theme.textColor
            selectionColor: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.35 : 0.45)
            selectedTextColor: Theme.textColor
            font.family: view.backend.fixedFamily
            font.pixelSize: view.fontSize
            tabStopDistance: numberMetrics.advanceWidth * 4
            Accessible.name: qsTr("Texte de %1").arg(view.name)
            Keys.onPressed: event => view.handleKey(event)

            // Pas le menu de Qt : la ligne et ses verbes
            ContextMenu.menu: null
            ContextMenu.onRequested: position => {
                const line = view.backend.lineInfo(edit.textDocument, edit.positionAt(position.x, position.y)).line
                const at = edit.mapToItem(view, position.x, position.y)
                view.lineMenuRequested(line, at.x, at.y)
            }
        }
    }
}
