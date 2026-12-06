pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiEditor

// Un document ouvert : numéros de ligne, texte coloré (maquette :
// .ed-surface, .ed-gutter, .ed-codewrap). Chaque onglet garde ainsi
// son historique d'annulation, son curseur et son défilement.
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
    property int fontSize: 13
    property bool wrap: false
    property bool showMinimap: false

    readonly property string name: path !== "" ? backend.fileName(path) : untitledName
    readonly property bool dirty: edit.textDocument.modified
    readonly property bool empty: edit.length === 0
    readonly property alias editor: edit
    readonly property var position: backend.lineInfo(edit.textDocument, edit.cursorPosition)
    // Au-delà, pas de coloration pour rester fluide
    readonly property bool large: edit.length > 2000000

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
        return ""
    }

    function reload() {
        const cursor = edit.cursorPosition
        const top = flick.contentY
        const error = load(path)
        if (error !== "")
            return error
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
        edit.cursorPosition = backend.lineStart(edit.textDocument, line)
        focusText()
    }

    // Ctrl+/ : commente ou décommente les lignes sélectionnées
    function toggleComment() {
        const tokens = { "C / C++": "//", "JavaScript": "//", "QML": "//", "Rust": "//",
            "Python": "#", "Shell": "#", "CMake": "#", "Configuration": "#" }
        const token = tokens[language]
        if (!token)
            return
        const range = backend.toggleComment(edit.textDocument, edit.selectionStart, edit.selectionEnd, token)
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
            let indentation = before.match(/^[ \t]*/)[0]
            if (/[{[(:]\s*$/.test(before))
                indentation += unit
            edit.insert(edit.cursorPosition, "\n" + indentation)
            event.accepted = true
        }
    }

    color: "transparent"
    clip: true

    CodeHighlighter {
        document: edit.textDocument
        language: view.language
        dark: Theme.darkMode
        enabled: !view.large
    }

    // Numéros de ligne (maquette : .ed-gutter)
    Item {
        id: gutter

        readonly property int digits: Math.max(2, String(edit.length >= 0 ? view.backend.blockCount(edit.textDocument) : 0).length)

        width: digits * numberMetrics.advanceWidth + 26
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
                width: gutter.width - 12
                y: modelData.y + edit.topPadding - flick.contentY
                height: modelData.height
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignTop
                text: modelData.number
                font: edit.font
                color: modelData.number === view.position.line ? Theme.textColor : Theme.subtleTextColor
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

            topPadding: 14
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

            // Ligne courante, sous le texte
            Rectangle {
                z: -1
                x: 0
                y: edit.cursorRectangle.y
                width: Math.max(edit.width, flick.width)
                height: edit.cursorRectangle.height
                visible: edit.selectionStart === edit.selectionEnd
                color: Theme.withAlpha(Theme.textColor, Theme.darkMode ? 0.05 : 0.06)
            }
        }
    }
}
