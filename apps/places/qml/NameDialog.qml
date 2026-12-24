import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Le nom d'un nouveau dossier ou fichier
NDialog {
    id: dialog

    property string operation: "folder"
    property url target

    function ask(operation, target, name) {
        this.operation = operation
        this.target = target
        nameField.text = name
        open()
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 385)
    modal: true
    title: operation === "file" ? qsTr("Nouveau fichier") : qsTr("Nouveau dossier")
    standardButtons: Dialog.Ok | Dialog.Cancel
    onOpened: {
        nameField.forceActiveFocus()
        nameField.selectAll()
    }
    onAccepted: {
        if (operation === "file")
            FileActions.createFile(target, nameField.text)
        else
            FileActions.createFolder(target, nameField.text)
    }
    contentItem: NTextField {
        id: nameField

        placeholderText: qsTr("Nom")
        Accessible.name: placeholderText
        onAccepted: dialog.accept()
    }
}
