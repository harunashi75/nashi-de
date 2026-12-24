import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Calme, le journal de confiance : ce qui a été fait pour toi, par qui et
// pourquoi, chaque ligne défaisable. Un écran calme, le temps de le lire,
// puis on revient. Voir design/calme/index.html (« 6 · Journal »).
Window {
    id: journalWindow

    property bool shown: false
    property date from: new Date()
    property date to: new Date()
    property string reply: ""
    // Relu à chaque changement du journal
    readonly property var entries: Journal.revision >= 0 && shown ? Journal.between(from, to) : []

    function show(start, end) {
        from = start
        to = end
        reply = ""
        shown = true
        Qt.callLater(() => {
            journalWindow.requestActivate()
            list.forceActiveFocus()
            list.currentIndex = list.count - 1
            list.positionViewAtEnd()
        })
    }

    function hide() {
        shown = false
    }

    function undo(index) {
        const entry = entries[index]
        if (!entry || !entry.undoable)
            return
        const result = NashiCore.undoEntry(entry.id)
        reply = result.message
        replyTimer.restart()
    }

    visible: shown || page.opacity > 0
    title: "Nashi Journal"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    LayerShell.Window.scope: "nashi-journal"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: shown
        ? LayerShell.Window.KeyboardInteractivityExclusive
        : LayerShell.Window.KeyboardInteractivityNone

    Timer {
        id: replyTimer
        interval: 4000
        onTriggered: journalWindow.reply = ""
    }

    Rectangle {
        id: page

        anchors.fill: parent
        color: Calme.bg
        opacity: journalWindow.shown ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Calme.slow; easing.type: Easing.InOutQuad } }

        // Un clic hors du journal : on revient
        TapHandler { onTapped: journalWindow.hide() }

        Column {
            id: box

            anchors.centerIn: parent
            width: Math.min(640, parent.width * 0.86)
            spacing: 18

            Text {
                text: qsTr("Ce qui a été fait pour toi, %1").arg(Journal.revision >= 0 ? Journal.heading() : "").toUpperCase()
                color: Calme.soft
                font { family: Calme.font; pixelSize: Theme.scaled(13); letterSpacing: 3 }
            }

            Text {
                visible: journalWindow.entries.length === 0
                text: qsTr("Rien encore. Ce que je ferai pour toi s’écrira ici, et chaque ligne se défera.")
                width: parent.width
                wrapMode: Text.WordWrap
                color: Calme.faint
                font { family: Calme.font; pixelSize: Theme.scaled(15) }
            }

            ListView {
                id: list

                width: parent.width
                height: Math.min(contentHeight, journalWindow.height * 0.62)
                visible: count > 0
                clip: true
                model: journalWindow.entries
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                highlightFollowsCurrentItem: false

                Keys.onReturnPressed: journalWindow.undo(currentIndex)
                Keys.onEnterPressed: journalWindow.undo(currentIndex)
                Keys.onDeletePressed: journalWindow.undo(currentIndex)
                Keys.onEscapePressed: journalWindow.hide()

                delegate: Item {
                    id: row

                    required property var modelData
                    required property int index
                    readonly property bool current: ListView.isCurrentItem && list.activeFocus

                    width: list.width
                    height: Math.max(what.implicitHeight, 20) + 22
                    opacity: modelData.undone ? 0.35 : 1

                    Accessible.role: Accessible.ListItem
                    Accessible.name: modelData.time + " " + modelData.who + " " + modelData.what
                        + (modelData.why ? " — " + modelData.why : "")

                    HoverHandler { id: rowHover }
                    // Le clic sur une ligne ne ferme pas le journal
                    TapHandler { onTapped: list.currentIndex = row.index }

                    Text {
                        id: time
                        x: 0
                        y: 11
                        width: Theme.scaled(56)
                        text: row.modelData.time
                        color: Calme.soft
                        font { family: Calme.font; pixelSize: Theme.scaled(15); strikeout: row.modelData.undone }
                    }

                    Text {
                        id: who
                        x: Theme.scaled(72)
                        y: 11
                        width: Theme.scaled(72)
                        elide: Text.ElideRight
                        text: row.modelData.who
                        color: row.modelData.refused ? Calme.warm : Calme.soft
                        font { family: Calme.font; pixelSize: Theme.scaled(15); strikeout: row.modelData.undone }
                    }

                    Text {
                        id: what
                        x: Theme.scaled(160)
                        y: 11
                        width: row.width - x - undoWord.width - 16
                        wrapMode: Text.WordWrap
                        textFormat: Text.StyledText
                        // Le pourquoi, plus pâle, après un tiret
                        text: row.modelData.what.replace(/&/g, "&amp;").replace(/</g, "&lt;")
                            + (row.modelData.why
                               ? " <font color=\"" + Calme.faint + "\">— "
                                 + row.modelData.why.replace(/&/g, "&amp;").replace(/</g, "&lt;") + "</font>"
                               : "")
                        color: Calme.ink
                        font { family: Calme.font; pixelSize: Theme.scaled(15); strikeout: row.modelData.undone }
                    }

                    Text {
                        id: undoWord
                        anchors.right: parent.right
                        y: 11
                        visible: row.modelData.undoable
                        text: qsTr("défaire")
                        color: undoHover.hovered || row.current ? Calme.ink : Calme.faint
                        font { family: Calme.font; pixelSize: Theme.scaled(15) }
                        Behavior on color { ColorAnimation { duration: Calme.fast } }

                        Accessible.role: Accessible.Button
                        Accessible.name: text
                        Accessible.onPressAction: journalWindow.undo(row.index)

                        HoverHandler { id: undoHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: journalWindow.undo(row.index) }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: Calme.line
                    }
                }
            }
        }

        // Où serait la ligne : la réponse, ou comment s'en servir
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Calme.lineBottom + 10
            text: journalWindow.reply !== "" ? journalWindow.reply
                : qsTr("↑ ↓ pour choisir · Entrée défait la ligne · Échap pour revenir")
            color: journalWindow.reply !== "" ? Calme.ink : Calme.faint
            font { family: Calme.font; pixelSize: Theme.scaled(13) }
        }
    }
}
