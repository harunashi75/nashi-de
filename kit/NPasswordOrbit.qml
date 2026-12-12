pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Le mot de passe de la connexion et du verrouillage : chaque caractère est une
// étoile en orbite autour de ce qu'on met au centre. Un vrai champ, invisible,
// reçoit la saisie. Ne lit aucun réglage.
Item {
    id: bar

    default property alias centre: middle.data

    property alias field: input
    property alias text: input.text
    property bool busy: false
    property bool contrast: false
    property real textScale: 1
    property string fontFamily: "Ubuntu"
    property string placeholder: ""
    property string submitName: ""
    property string revealName: ""
    property string submitLabel: ""
    property string revealLabel: ""
    property string hideLabel: ""
    property real radius: 150

    readonly property color tone: contrast ? "#ffffff" : "#c5b5ff"

    signal submitted()

    implicitWidth: 2 * radius + 150
    implicitHeight: 2 * radius + 16

    // Vide le champ et masque de nouveau le mot de passe
    function reset() {
        input.revealed = false
        input.clear()
    }

    // Les étoiles éclatent : mot de passe refusé
    function burst() {
        ghosts.count = Math.min(40, input.length)
        blast.restart()
    }

    // Les étoiles tombent vers le centre pendant la vérification
    property real pull: busy ? 1 : 0
    Behavior on pull { NumberAnimation { duration: 600; easing.type: Easing.InCubic } }
    property real spin: 0
    property real blasted: 1

    NumberAnimation { id: blast; target: bar; property: "blasted"; from: 0; to: 1; duration: 700; easing.type: Easing.OutCubic }

    Timer {
        interval: 33
        repeat: true
        running: !bar.contrast && bar.visible && (input.length > 0 || bar.busy)
        onTriggered: bar.spin = (bar.spin + (bar.busy ? 0.17 : 0.008)) % (2 * Math.PI)
    }

    function angleOf(index, count) {
        return -Math.PI / 2 + index * 2 * Math.PI / Math.max(14, count) + spin
    }

    TextField {
        id: input
        objectName: "password"

        property bool revealed: false

        anchors.centerIn: parent
        width: 2 * bar.radius
        height: 40
        opacity: 0
        enabled: !bar.busy
        echoMode: TextInput.Password
        inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
        Accessible.name: bar.placeholder
        onAccepted: bar.submitted()

        onTextChanged: {
            while (marks.count < Math.min(40, length))
                marks.append({})
            while (marks.count > Math.min(40, length))
                marks.remove(marks.count - 1)
        }
    }

    // L'orbite
    Rectangle {
        anchors.centerIn: parent
        width: 2 * bar.radius
        height: width
        radius: bar.radius
        visible: !bar.busy
        color: "transparent"
        border.width: input.activeFocus ? 1.5 : 1
        border.color: Qt.rgba(bar.tone.r, bar.tone.g, bar.tone.b,
                              bar.contrast ? 0.9 : input.length > 0 ? 0.3 : input.activeFocus ? 0.18 : 0.08)
    }

    MouseArea {
        anchors.fill: parent
        onPressed: mouse => {
            input.forceActiveFocus()
            mouse.accepted = false
        }
    }

    Item {
        id: middle
        anchors.centerIn: parent
        width: childrenRect.width
        height: childrenRect.height
    }

    ListModel { id: marks }

    Repeater {
        model: marks

        delegate: Item {
            id: mark

            required property int index

            // Elle arrive de loin, puis rejoint l'orbite
            property real born: 0
            NumberAnimation on born { to: 1; duration: 280; easing.type: Easing.OutCubic }

            readonly property real angle: bar.angleOf(index, marks.count)
            readonly property real away: bar.radius * (1 - bar.pull * 0.85) + (1 - born) * 120
            readonly property real dx: Math.cos(angle) * away
            readonly property real dy: Math.sin(angle) * away

            x: bar.width / 2 + dx
            y: bar.height / 2 + dy

            // Le fil vers l'étoile précédente
            Rectangle {
                readonly property real before: bar.angleOf(mark.index - 1, marks.count)
                readonly property real tx: Math.cos(before) * mark.away - mark.dx
                readonly property real ty: Math.sin(before) * mark.away - mark.dy

                visible: mark.index > 0 && mark.born === 1
                width: Math.hypot(tx, ty)
                height: 1
                transformOrigin: Item.Left
                rotation: Math.atan2(ty, tx) * 180 / Math.PI
                color: Qt.rgba(bar.tone.r, bar.tone.g, bar.tone.b, 0.45)
            }
            Rectangle {
                x: -13; y: -13; width: 26; height: 26; radius: 13
                color: Qt.rgba(bar.tone.r, bar.tone.g, bar.tone.b, 0.2)
            }
            Rectangle {
                x: -5; y: -5; width: 10; height: 10; radius: 5
                color: "#f3f0ff"
            }
            Text {
                x: -width / 2
                y: -27
                visible: input.revealed
                textFormat: Text.PlainText
                text: input.revealed ? input.text.charAt(mark.index) : ""
                color: "#f3f0ff"
                font { family: bar.fontFamily; pixelSize: 16 * bar.textScale }
            }
        }
    }

    Repeater {
        id: ghosts
        property int count: 0
        model: count

        delegate: Rectangle {
            required property int index
            readonly property real angle: bar.angleOf(index, ghosts.count)
            readonly property real away: bar.radius * (1 + bar.blasted * 2)

            x: bar.width / 2 + Math.cos(angle) * away - 5
            y: bar.height / 2 + Math.sin(angle) * away - 5
            width: 10; height: 10; radius: 5
            color: "#ff9fb2"
            opacity: 1 - bar.blasted
        }
    }

    NAstre {
        objectName: "submitButton"
        x: 0
        y: bar.height / 2 - radius
        visible: input.length > 0 && !bar.busy
        radius: 18
        tone: bar.tone
        label: bar.submitLabel
        Accessible.name: bar.submitName
        onClicked: bar.submitted()
    }
    NAstre {
        x: bar.width - width
        y: bar.height / 2 - radius
        visible: input.length > 0 && !bar.busy
        radius: 18
        tone: bar.tone
        selected: input.revealed
        label: input.revealed ? bar.hideLabel : bar.revealLabel
        Accessible.name: bar.revealName
        onClicked: {
            input.revealed = !input.revealed
            input.forceActiveFocus()
        }
    }
}
