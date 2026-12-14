import QtQuick

// La ligne du mot de passe en Calme : un trait fin, et un point par caractère.
// Connexion, verrouillage et phrase du disque. Ne dépend que de QtQuick.
FocusScope {
    id: line

    property alias text: field.text
    property alias field: field
    property string placeholder: ""
    // Refusé : le trait rougit un instant
    property bool bad: false
    property bool busy: false

    property color ink: "#ecebe8"
    property color soft: "#9d9b95"
    property color faint: "#807e79"
    property color lineColor: "#2a2a2b"
    property color badColor: "#e08a8a"
    property string fontFamily: "Ubuntu"
    property real textSize: 16

    signal submitted()
    // Un caractère tapé ou effacé (Airi écoute)
    signal typed()

    function reset() {
        field.clear()
    }

    implicitWidth: 340
    implicitHeight: 40

    TextInput {
        id: field

        anchors.fill: parent
        focus: true
        // Invisible : seuls les points se voient
        opacity: 0
        echoMode: TextInput.Password
        passwordMaskDelay: 0
        cursorVisible: false
        readOnly: line.busy
        onAccepted: line.submitted()
        onTextEdited: line.typed()
        Accessible.role: Accessible.EditableText
        Accessible.passwordEdit: true
        Accessible.name: line.placeholder
    }

    Text {
        anchors.centerIn: parent
        visible: line.text === ""
        text: line.placeholder
        color: line.faint
        font { family: line.fontFamily; pixelSize: line.textSize }
    }

    Row {
        anchors.centerIn: parent
        spacing: 9

        Repeater {
            model: Math.min(line.text.length, 28)

            Rectangle {
                width: 5
                height: 5
                radius: 2.5
                color: line.ink
                opacity: line.busy ? busyPulse.value : 1
                NumberAnimation on scale { from: 0; to: 1; duration: 250; easing.type: Easing.OutCubic }
            }
        }
    }

    // En attente de la réponse : les points battent doucement
    QtObject {
        id: busyPulse
        property real value: 1
        SequentialAnimation on value {
            running: line.busy
            loops: Animation.Infinite
            NumberAnimation { to: 0.35; duration: 600; easing.type: Easing.InOutSine }
            NumberAnimation { to: 1; duration: 600; easing.type: Easing.InOutSine }
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: line.bad ? line.badColor : line.text !== "" ? line.soft : line.lineColor
        Behavior on color { ColorAnimation { duration: 400 } }
    }
}
