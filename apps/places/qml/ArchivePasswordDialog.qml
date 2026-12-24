import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Le mot de passe d'une archive, celle où l'on est (browsed) ou une qu'on
// extrait : renoncer annule alors son extraction
NDialog {
    id: dialog

    property var session: null
    property var browsed: null

    function ask(session) {
        this.session = session
        passwordField.text = ""
        open()
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 385)
    modal: true
    title: qsTr("Archive protégée")
    standardButtons: Dialog.Ok | Dialog.Cancel
    onOpened: passwordField.forceActiveFocus()
    onAccepted: session?.retryWithPassword(passwordField.text)
    onRejected: {
        if (session && session !== browsed)
            session.cancel()
    }
    contentItem: NTextField {
        id: passwordField

        echoMode: TextInput.Password
        placeholderText: qsTr("Mot de passe")
        Accessible.name: placeholderText
        onAccepted: dialog.accept()
    }
}
