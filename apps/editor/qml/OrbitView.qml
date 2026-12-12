pragma ComponentBehavior: Bound

import QtQuick
import NashiKit
import NashiEditor

// Ton texte, seul : les autres fichiers ouverts sont des lunes, et le passé un
// fil qu'on tire. Le texte lui-même est posé par-dessus, par la fenêtre.
NScene {
    id: scene

    property EditorView view: null
    property var documents: []
    property int current: -1

    signal selectRequested(int index)
    signal command(string phrase)

    // Pas d'annulation remontés avec le fil
    property int back: 0
    readonly property int reachBack: 30
    property bool pulling: false

    help: qsTr("Ton texte, seul. Les autres fichiers sont des lunes ; en haut, tire le fil pour revenir en arrière.")
    placeholder: qsTr("« va à salut », « ligne 12 », « enregistre »… (Ctrl+L)")
    chips: [qsTr("ouvrir…"), qsTr("fichiers…"), qsTr("commandes…")]

    onAsked: phrase => command(phrase)
    onViewChanged: {
        back = 0
        if (visible && view)
            Qt.callLater(() => { if (scene.view) scene.view.focusText() })
    }
    // Le clavier va au texte, pas à la ligne « demande »
    onVisibleChanged: if (visible && view) Qt.callLater(() => { if (scene.view) scene.view.focusText() })

    Connections {
        target: scene.view ? scene.view.editor : null
        function onTextChanged() {
            if (!scene.pulling)
                scene.back = 0
        }
    }

    function pull(steps) {
        if (!view)
            return
        const edit = view.editor
        pulling = true
        while (back < steps && edit.canUndo) {
            edit.undo()
            ++back
        }
        while (back > steps && edit.canRedo) {
            edit.redo()
            --back
        }
        pulling = false
    }

    // Le fil du temps
    Item {
        id: thread

        x: scene.cx - width / 2
        y: 14
        width: Math.min(280, scene.stageItem.width - 40)
        height: 20

        Rectangle {
            y: 9
            width: parent.width
            height: 2
            color: Theme.hue(0.3)
        }
        Repeater {
            model: 8

            delegate: Rectangle {
                required property int index

                x: index * (thread.width / 7) - 2.5
                y: 7.5
                width: 5
                height: 5
                radius: 2.5
                color: Theme.hue(0.6)
            }
        }
        Rectangle {
            x: thread.width * (1 - scene.back / scene.reachBack) - width / 2
            y: 2
            width: 16
            height: 16
            radius: 8
            color: Theme.accentColor
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: -14
            text: scene.back === 0 ? qsTr("maintenant") : qsTr("%n pas en arrière", "", scene.back)
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
        }
        MouseArea {
            function follow(x) {
                scene.pull(Math.round((1 - Math.max(0, Math.min(1, x / width))) * scene.reachBack))
            }

            anchors.fill: parent
            anchors.margins: -6
            cursorShape: Qt.SizeHorCursor
            onPressed: mouse => follow(mouse.x - 6)
            onPositionChanged: mouse => follow(mouse.x - 6)
        }
    }

    Column {
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        width: 130
        spacing: 12
        visible: scene.documents.length > 1

        Repeater {
            model: scene.documents

            delegate: Item {
                id: moon

                required property var modelData
                required property int index

                width: parent.width
                height: visible ? 50 : 0
                visible: index !== scene.current && index < 9

                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: modelData.name
                Keys.onReturnPressed: scene.selectRequested(index)

                NOrb {
                    cx: parent.width / 2
                    cy: 16 + Math.sin(scene.t + moon.index) * 3
                    radius: 11
                    hue: (moon.index % 6) * 0.08 - 0.2
                    strength: moon.modelData.dirty ? 0.9 : 0.55
                }
                Text {
                    y: 34
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideMiddle
                    textFormat: Text.PlainText
                    text: (moon.modelData.dirty ? "• " : "") + moon.modelData.name
                    color: Theme.mutedTextColor
                    font.pixelSize: 11
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: scene.selectRequested(moon.index)
                }
            }
        }
    }
}
