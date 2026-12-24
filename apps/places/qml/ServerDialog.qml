import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Se connecter à un serveur SMB ou SFTP
NDialog {
    id: dialog

    signal chosen(string location)
    signal refused(string message)

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 450)
    modal: true
    title: qsTr("Se connecter à un serveur")
    standardButtons: Dialog.Open | Dialog.Cancel
    onOpened: serverField.forceActiveFocus()
    onAccepted: {
        const location = serverField.text.trim()
        serverField.clear()
        if (/^(smb|sftp):\/\//i.test(location)) {
            chosen(location)
        } else {
            refused(qsTr("Saisissez une adresse qui commence par smb:// ou sftp://."))
        }
    }
    contentItem: NTextField {
        id: serverField

        placeholderText: "smb://serveur/partage"
        Accessible.name: qsTr("Adresse SMB ou SFTP")
        onAccepted: dialog.accept()
    }
}
