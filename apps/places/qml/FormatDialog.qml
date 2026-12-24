pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Formater un volume : système de fichiers, nom, effacement sûr
NDialog {
    id: dialog

    required property var filesystems
    property string deviceName: ""

    signal submitted(string filesystem, string label, bool erase)

    function ask(device, suggestedLabel) {
        deviceName = device
        title = qsTr("Formater %1").arg(device)
        nameField.text = suggestedLabel
        erase.checked = false
        fsBox.currentIndex = 0
        open()
    }

    anchors.centerIn: Overlay.overlay
    width: Math.min(460, (parent?.width ?? 460) - 40)
    modal: true
    standardButtons: Dialog.Ok | Dialog.Cancel
    onAccepted: submitted(fsBox.currentValue, nameField.text, erase.checked)

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("Toutes les données de ce volume seront effacées.")
            color: Theme.dangerColor
            font.pixelSize: Theme.scaled(13)
            font.weight: Font.Normal
            wrapMode: Text.Wrap
        }

        Text { text: qsTr("Système de fichiers"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NComboBox {
            id: fsBox

            Layout.fillWidth: true
            model: dialog.filesystems
            textRole: "text"
            valueRole: "value"
            Accessible.name: qsTr("Système de fichiers")
        }

        Text { text: qsTr("Nom"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NTextField {
            id: nameField

            Layout.fillWidth: true
            inCard: true
            maximumLength: 32
            placeholderText: qsTr("Sans nom")
            Accessible.name: qsTr("Nom du volume")
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text { text: qsTr("Écraser les données"); color: Theme.textColor; font.pixelSize: Theme.scaled(13) }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Remplit le volume de zéros : plus lent, mais rien ne peut être récupéré.")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontCaption
                    wrapMode: Text.Wrap
                }
            }
            NSwitch {
                id: erase

                Accessible.name: qsTr("Écraser les données")
                onToggled: value => checked = value
            }
        }
    }
}
