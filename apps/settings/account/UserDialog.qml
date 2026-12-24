import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Gérer un autre compte : nom, type, mot de passe, suppression
NDialog {
    id: dialog

    property string path: ""
    // Suit les changements faits par le service
    readonly property var user: AccountSettings.users.find(entry => entry.path === path) ?? ({})
    property bool confirmDelete: false
    property bool removeFiles: false

    signal passwordRequested(var user)

    function edit(target) {
        path = target.path
        realName.text = target.realName ?? ""
        confirmDelete = false
        removeFiles = false
        open()
    }

    title: user.realName || user.userName || ""
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, parent ? parent.width - 40 : 480)

    // Compte supprimé pendant que le dialogue était ouvert
    onUserChanged: if (opened && user.path === undefined) close()

    contentItem: ColumnLayout {
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Avatar {
                user: dialog.user
                size: 56
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: dialog.user.userName ?? ""
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(14)
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    text: dialog.user.admin ? qsTr("Administrateur") : qsTr("Utilisateur standard")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(13)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.confirmDelete
            spacing: 8

            NTextField {
                id: realName

                Layout.fillWidth: true
                inCard: true
                placeholderText: qsTr("Nom complet")
                Accessible.name: qsTr("Nom complet")
                onAccepted: rename.clicked()
            }
            NButton {
                id: rename

                text: qsTr("Renommer")
                enabled: realName.text.trim() !== (dialog.user.realName ?? "")
                onClicked: AccountSettings.setRealName(dialog.path, realName.text)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.confirmDelete

            Text {
                Layout.fillWidth: true
                text: qsTr(qsTr("Administrateur"))
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
            NSwitch {
                Accessible.name: qsTr(qsTr("Administrateur"))
                enabled: !AccountSettings.busy
                checked: dialog.user.admin === true
                onToggled: value => AccountSettings.setAdmin(dialog.path, value)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.confirmDelete

            Text {
                Layout.fillWidth: true
                text: qsTr("Mot de passe")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
            NButton {
                text: qsTr("Changer…")
                onClicked: {
                    dialog.close()
                    dialog.passwordRequested(dialog.user)
                }
            }
        }

        // Suppression, en deux temps
        Text {
            Layout.fillWidth: true
            visible: dialog.confirmDelete
            text: qsTr("Supprimer le compte « %1 » ? Cette personne ne pourra plus se connecter.").arg(dialog.user.userName ?? "")
            color: Theme.textColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.confirmDelete

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: qsTr("Supprimer aussi ses fichiers")
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(13)
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Son dossier personnel sera effacé définitivement.")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(13)
                    wrapMode: Text.WordWrap
                }
            }
            NSwitch {
                Accessible.name: qsTr("Supprimer aussi ses fichiers")
                checked: dialog.removeFiles
                onToggled: value => dialog.removeFiles = value
            }
        }
    }

    footer: Item {
        implicitHeight: 58

        NButton {
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.top: parent.top
            visible: !dialog.confirmDelete
            text: qsTr("Supprimer le compte…")
            onClicked: dialog.confirmDelete = true
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: parent.top
            spacing: 8

            NButton {
                visible: dialog.confirmDelete
                text: qsTr("Annuler")
                onClicked: dialog.confirmDelete = false
            }
            NButton {
                visible: dialog.confirmDelete
                primary: true
                text: qsTr("Supprimer")
                onClicked: {
                    AccountSettings.deleteUser(dialog.path, dialog.removeFiles)
                    dialog.close()
                }
            }
            NButton {
                visible: !dialog.confirmDelete
                text: qsTr("Fermer")
                onClicked: dialog.close()
            }
        }
    }
}
