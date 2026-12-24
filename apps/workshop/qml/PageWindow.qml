pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiWorkshop

// La page (design/calme/atelier.html) : du papier et un curseur. Un titre,
// du texte ; on sélectionne un mot pour voir ses verbes, ou on tape « # »,
// « ## » et « - » en début de ligne. Tout se garde seul, en .odt.
NWindow {
    id: window

    property url initialDocument
    // Sans fichier : une page neuve de ce nom
    property string initialName: ""

    readonly property var openItems: page.onDisk ? [page.url] : []
    property string notice: ""
    readonly property int paperWidth: Math.min(660, Math.floor((width - 48) * 0.92))

    function say(text) {
        notice = text
        dismiss.restart()
    }

    onActiveChanged: {
        if (active)
            TableRemote.activatedPage(page)
    }

    title: page.name
    width: 900
    height: 660
    visible: true

    onClosing: page.flush()

    PageDocument {
        id: page

        onExported: (name, error) => window.say(error !== "" ? error : qsTr("%1 créé à côté").arg(name))
    }

    // Ce que la ligne demande à cette page
    Connections {
        target: TableRemote

        function onPageAsked(asked, verb, value) {
            if (asked !== page)
                return
            window.requestActivate()
            if (verb === "export") {
                window.say(qsTr("Export en cours…"))
                page.exportAs(value)
            } else if (verb === "undo") {
                if (!page.undo())
                    window.say(qsTr("Rien à annuler."))
            }
        }
    }

    Component.onCompleted: {
        page.attach(edit)
        if (initialDocument.toString() === "")
            page.create(initialName)
        else if (!page.open(initialDocument))
            failed.visible = true
        TableRemote.activatedPage(page)
        if (!failed.visible) {
            edit.cursorPosition = 0
            edit.forceActiveFocus()
        }
    }

    Timer {
        id: dismiss

        interval: 5000
        onTriggered: window.notice = ""
    }

    // « nom · dossier · état », comme le tableau
    titleComponent: Component {
        Item {
            Text {
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width)
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
                font.pixelSize: Theme.fontSmall
                color: page.state === PageDocument.Failed || page.state === PageDocument.ChangedElsewhere
                    ? Theme.dangerColor : Theme.subtleTextColor
                text: {
                    let state = qsTr("gardé")
                    if (page.readOnly)
                        state = qsTr("a plus que du texte : lecture seule")
                    else if (page.state === PageDocument.Writing)
                        state = "…"
                    else if (page.state === PageDocument.Failed)
                        state = qsTr("non enregistré")
                    else if (page.state === PageDocument.ChangedElsewhere)
                        state = qsTr("modifié ailleurs : rouvre-la")
                    else if (!page.onDisk)
                        state = qsTr("nouvelle")
                    return page.name + " · " + page.folder + " · " + state
                }
            }
        }
    }

    Text {
        id: failed

        anchors.centerIn: parent
        visible: false
        text: qsTr("Cette page ne se lit pas.")
        color: Theme.mutedTextColor
    }

    Item {
        id: surface

        anchors.fill: parent
        visible: !failed.visible

        HoverHandler { id: surfaceHover }

        Flickable {
            id: scroll

            anchors {
                fill: parent
                bottomMargin: 40
            }
            contentWidth: width
            contentHeight: edit.height + 120
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            ScrollBar.vertical: NScrollBar {}

            // Le curseur reste à l'écran quand on écrit
            function follow() {
                const rect = edit.cursorRectangle
                const top = edit.y + rect.y
                if (top < contentY)
                    contentY = Math.max(0, top - 24)
                else if (top + rect.height > contentY + height)
                    contentY = top + rect.height - height + 48
            }

            TextEdit {
                id: edit

                x: Math.max(0, (scroll.width - window.paperWidth) / 2)
                y: 48
                width: window.paperWidth
                height: Math.max(implicitHeight, scroll.height - 120)
                textFormat: TextEdit.RichText
                wrapMode: TextEdit.Wrap
                readOnly: page.readOnly
                persistentSelection: true
                selectByMouse: true
                color: Theme.textColor
                selectionColor: Theme.withAlpha(Theme.accentColor, 0.3)
                selectedTextColor: Theme.textColor
                font.family: "serif"
                font.pixelSize: 17
                Accessible.name: qsTr("Page")

                onCursorRectangleChanged: scroll.follow()
                onSelectedTextChanged: {
                    if (selectedText === "")
                        verbs.hide()
                }

                Keys.onPressed: event => {
                    if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                            && !(event.modifiers & Qt.ShiftModifier) && page.enter(cursorPosition))
                        event.accepted = true
                }

                // « Un titre » et « Écris… » se lisent là où le texte viendra
                Text {
                    visible: page.titleEmpty
                    x: edit.positionToRectangle(0).x
                    y: edit.positionToRectangle(0).y
                    text: qsTr("Un titre")
                    color: Theme.subtleTextColor
                    font.pixelSize: 32
                    font.weight: Font.Light
                    font.family: edit.font.family
                }

                Text {
                    visible: page.bodyStart >= 0
                    x: edit.positionToRectangle(Math.max(0, page.bodyStart)).x
                    y: edit.positionToRectangle(Math.max(0, page.bodyStart)).y
                    text: qsTr("Écris…")
                    color: Theme.subtleTextColor
                    font: edit.font
                }

                // On choisit les mots d'abord, les verbes viennent ensuite
                TapHandler {
                    acceptedButtons: Qt.LeftButton
                    onPressedChanged: {
                        if (!pressed)
                            Qt.callLater(window.showVerbs)
                    }
                }
            }
        }

        NVerbs {
            id: verbs

            words: [qsTr("titre"), qsTr("texte"), qsTr("gras"), qsTr("italique"), qsTr("liste")]
            onChosen: word => window.apply(words.indexOf(word))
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
            text: page.words === 1 ? qsTr("1 mot") : qsTr("%1 mots").arg(page.words)
        }
    }

    function showVerbs() {
        if (edit.selectedText === "" || page.readOnly)
            return
        const rect = edit.positionToRectangle(edit.selectionStart)
        const point = edit.mapToItem(surface, rect.x, rect.y)
        verbs.showAt(point.x, point.y - 40)
    }

    function apply(at) {
        const verbs = ["titre", "texte", "gras", "italique", "liste"]
        const start = edit.selectionStart
        const end = edit.selectionEnd
        page.apply(verbs[at], start, end)
        edit.select(start, end)
    }

    Shortcut {
        sequence: "Ctrl+B"
        enabled: edit.selectedText !== ""
        onActivated: window.apply(2)
    }

    Shortcut {
        sequence: "Ctrl+I"
        enabled: edit.selectedText !== ""
        onActivated: window.apply(3)
    }
}
