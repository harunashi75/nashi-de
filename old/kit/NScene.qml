import QtQuick
import QtQuick.Controls

// Base d'une scène Orbite : une phrase qui explique le geste (ou ce qu'Airi
// répond), la scène, puis la ligne où l'on demande avec ses mots.
FocusScope {
    id: scene

    default property alias content: stage.data

    property string help: ""
    property string placeholder: ""
    // Des idées de phrases, à toucher
    property var chips: []
    // Secondes écoulées, pour le mouvement (figé si le mouvement est réduit)
    property real t: 0
    property string spoken: ""
    // Ce qui est en train de s'écrire : les scènes s'en servent pour chercher
    readonly property alias typed: words.text

    readonly property real cx: stage.width / 2
    readonly property real cy: stage.height / 2
    readonly property real reach: Math.max(70, Math.min(stage.width * 0.32, stage.height * 0.46, 260))
    readonly property alias stageItem: stage

    signal asked(string text)

    function clear() {
        words.text = ""
    }
    function focusAsk() {
        words.forceActiveFocus()
    }

    function say(text) {
        spoken = text
        hush.restart()
    }

    Timer { id: hush; interval: 6000; onTriggered: scene.spoken = "" }

    Timer {
        interval: 40
        repeat: true
        running: scene.visible && !Theme.reduceMotion && scene.Window.active
        onTriggered: scene.t += 0.04
    }

    // Écrire n'importe où va à la ligne « demande »
    onVisibleChanged: if (visible) words.forceActiveFocus()
    Component.onCompleted: words.forceActiveFocus()

    Text {
        id: caption

        anchors { top: parent.top; horizontalCenter: parent.horizontalCenter; topMargin: 4 }
        width: Math.min(640, parent.width - 40)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: scene.spoken || scene.help
        color: scene.spoken ? Theme.accentTextColor : Theme.mutedTextColor
        font.pixelSize: scene.spoken ? 15 : 13
    }

    Item {
        id: stage

        anchors { top: caption.bottom; bottom: foot.top; left: parent.left; right: parent.right; margins: 8 }
    }

    Column {
        id: foot

        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 16 }
        width: Math.min(560, parent.width - (airi.visible ? 2 * airi.width + 60 : 32))
        spacing: 10

        Flow {
            id: ideas

            // Centré : la largeur du Flow est celle de ses bulles, sur une ligne
            readonly property real wanted: {
                let total = 0
                for (let i = 0; i < repeater.count; ++i)
                    total += (repeater.itemAt(i)?.width ?? 0) + spacing
                return total - spacing
            }

            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.max(0, Math.min(parent.width, wanted))
            spacing: 7
            visible: repeater.count > 0

            Repeater {
                id: repeater

                model: scene.chips

                delegate: NPill {
                    required property string modelData

                    text: modelData
                    onClicked: scene.asked(modelData)
                }
            }
        }

        NTextField {
            id: words

            width: parent.width
            implicitHeight: 46
            focus: true
            horizontalAlignment: TextInput.AlignHCenter
            Accessible.name: scene.placeholder
            // Celle de Qt s'efface quand la ligne centrée a le curseur
            Text {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                visible: words.text === ""
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: scene.placeholder
                color: Theme.subtleTextColor
                font.pixelSize: 13
            }

            onAccepted: {
                const phrase = text.trim()
                if (phrase === "")
                    return
                text = ""
                scene.asked(phrase)
            }
        }
    }

    NAiri {
        id: airi

        anchors { left: parent.left; bottom: parent.bottom; leftMargin: 16; bottomMargin: 10 }
        width: 66
        visible: scene.width >= 700
        animated: !Theme.reduceMotion
        mood: scene.spoken ? "happy" : words.text !== "" ? "listening" : "idle"
    }
}
