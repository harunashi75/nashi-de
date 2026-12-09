import QtQuick
import QtQuick.Controls.Basic

// Mot de passe de la connexion et du verrouillage : champ en pilule et bouton
// rond pour entrer. Couleurs fixes de Nashi Vision.
Row {
    id: bar

    property alias field: input
    property alias text: input.text
    property bool busy: false
    property bool contrast: false
    property real textScale: 1
    property string fontFamily: "Ubuntu"
    property string placeholder: ""
    property string submitName: ""
    property string revealName: ""

    signal submitted()

    spacing: 10

    // Vide le champ et masque de nouveau le mot de passe
    function reset() {
        input.revealed = false
        input.clear()
    }

    TextField {
        id: input
        objectName: "password"

        property bool revealed: false

        width: 340
        height: 56
        enabled: !bar.busy
        echoMode: revealed ? TextInput.Normal : TextInput.Password
        inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
        placeholderText: bar.placeholder
        placeholderTextColor: "#9c98b3"
        color: "#f3f0ff"
        selectionColor: "#c5b5ff"
        selectedTextColor: "#1a1530"
        font { family: bar.fontFamily; pixelSize: 17 * bar.textScale }
        verticalAlignment: TextInput.AlignVCenter
        leftPadding: 24
        rightPadding: 56
        Accessible.name: bar.placeholder
        onAccepted: bar.submitted()
        background: Rectangle {
            radius: height / 2
            color: bar.contrast ? "#000000" : "#cc14121e"
            border.color: input.activeFocus ? "#c5b5ff" : bar.contrast ? "#ffffff" : "#2a2638"
        }

        // Afficher le mot de passe
        Rectangle {
            id: reveal
            anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
            width: 40
            height: 40
            radius: 20
            color: input.revealed ? "#33c5b5ff" : revealMouse.containsMouse ? "#23202f" : "transparent"
            border.width: activeFocus ? 2 : 0
            border.color: "#c5b5ff"
            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: bar.revealName
            Accessible.onPressAction: input.revealed = !input.revealed
            Keys.onSpacePressed: input.revealed = !input.revealed
            Keys.onReturnPressed: input.revealed = !input.revealed

            Text {
                anchors.centerIn: parent
                text: "◉"
                color: "#b7b2cc"
                font.pixelSize: 15
            }
            MouseArea {
                id: revealMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: input.revealed = !input.revealed
            }
        }
    }

    Rectangle {
        objectName: "submitButton"
        width: 56
        height: 56
        radius: 28
        color: goMouse.containsMouse ? "#d6caff" : "#c5b5ff"
        opacity: bar.busy ? 0.6 : 1
        border.width: activeFocus ? 2 : 0
        border.color: "#ffffff"
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: bar.submitName
        Accessible.onPressAction: bar.submitted()
        Keys.onSpacePressed: bar.submitted()
        Keys.onReturnPressed: bar.submitted()
        Keys.onEnterPressed: bar.submitted()

        Text {
            anchors.centerIn: parent
            text: bar.busy ? "…" : "→"
            color: "#1a1530"
            font { family: bar.fontFamily; pixelSize: 24 }
        }
        MouseArea {
            id: goMouse
            anchors.fill: parent
            enabled: !bar.busy
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: bar.submitted()
        }
    }
}
