import QtQuick

import NashiKit
import NashiSettings

// Saisie d'un raccourci : un clic, puis la combinaison de touches.
// Échap annule. Émet recorded(séquence) avec le texte « portable »
// (Ctrl+Alt+K) ; à l'appelant de vérifier les conflits et d'enregistrer.
Rectangle {
    id: recorder

    property string sequence: ""
    property bool recording: false
    property string placeholder: qsTr("Ajouter un raccourci")
    // Texte affiché tel quel quand plusieurs touches sont déjà réglées
    property string displayed: ""

    signal recorded(string sequence)

    implicitWidth: Math.max(150, label.implicitWidth + 32)
    implicitHeight: 38

    radius: 14

    color: recording ? Theme.accentSoftColor : Theme.panelCardColor
    border.width: recording ? 2 : 1
    border.color: recording ? Theme.accentColor : Theme.hairlineColor

    Text {
        id: label

        anchors.centerIn: parent

        text: recorder.recording
            ? qsTr("Appuyez sur les touches…")
            : recorder.displayed !== ""
                ? recorder.displayed
                : recorder.sequence === ""
                    ? recorder.placeholder
                    : ShortcutHelper.displayText(recorder.sequence)
        color: recorder.recording ? Theme.accentTextColor : Theme.textColor
        font.pixelSize: 13
        font.weight: Font.DemiBold
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor

        onClicked: {
            recorder.recording = true
            recorder.forceActiveFocus()
        }
    }

    onActiveFocusChanged: {
        if (!activeFocus)
            recording = false
    }

    Keys.onPressed: (event) => {
        if (!recorder.recording)
            return

        event.accepted = true

        if (event.key === Qt.Key_Escape && event.modifiers === Qt.NoModifier) {
            recorder.recording = false
            return
        }

        const text = ShortcutHelper.sequenceFromKey(event.key, event.modifiers)

        // Seulement Ctrl / Alt / Maj : on attend la vraie touche
        if (text === "")
            return

        recorder.recording = false
        recorder.recorded(text)
    }
}
