import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Aller à une adresse : un chemin, « ~/ » ou un serveur
NDialog {
    id: dialog

    // L'adresse proposée, et celle qu'on a tapée
    property string here: ""
    signal chosen(string where)

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 450)
    modal: true
    title: qsTr("Aller à…")
    standardButtons: Dialog.Open | Dialog.Cancel
    onOpened: {
        goField.text = here
        goField.forceActiveFocus()
        goField.selectAll()
    }
    onAccepted: {
        const where = goField.text.trim()
        if (where !== "")
            chosen(where)
    }
    contentItem: NTextField {
        id: goField

        placeholderText: qsTr("/chemin, ~/Documents, smb://…")
        Accessible.name: qsTr("Adresse")
        onAccepted: dialog.accept()
    }
}
