pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Compte : le sien (photo, nom, mot de passe) et les autres comptes de
// l'ordinateur, par AccountsService
ColumnLayout {
    id: page

    readonly property var me: AccountSettings.currentUser
    readonly property var others: AccountSettings.users.filter(user => !user.current)

    spacing: 10

    PageHeader {
        title: "Compte"
        subtitle: "Votre profil et les autres comptes de l’ordinateur"
    }

    ErrorBanner { id: errorBanner }

    Connections {
        target: AccountSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    Text {
        Layout.fillWidth: true

        visible: !AccountSettings.available
        text: "Le service des comptes (AccountsService) ne répond pas : "
            + "seul le verrouillage est disponible."
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    // Profil (maquette : .ns-brand)
    NCard {
        Layout.fillWidth: true

        visible: AccountSettings.available
        radius: 23
        padding: 18

        RowLayout {
            spacing: 18

            Item {
                implicitWidth: 72
                implicitHeight: 72

                Avatar {
                    anchors.fill: parent
                    user: page.me
                    size: 72
                }

                // Pastille « changer la photo »
                Rectangle {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: 26
                    height: 26
                    radius: 13
                    color: pictureArea.containsMouse ? Qt.lighter(Theme.accentColor, 1.08) : Theme.accentColor
                    border.width: 2
                    border.color: Theme.cardColor

                    NIcon {
                        anchors.centerIn: parent
                        name: "document-edit-symbolic"
                        tint: Theme.inkColor
                        size: 12
                    }
                }

                MouseArea {
                    id: pictureArea

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    Accessible.role: Accessible.Button
                    Accessible.name: "Changer la photo"
                    onClicked: pictureDialog.open()
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: page.me.realName || page.me.userName || ""
                    color: Theme.textColor
                    font.pixelSize: 20
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: (page.me.userName ?? "") + " · "
                        + (page.me.admin ? "Administrateur" : "Utilisateur standard")
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
            }
        }
    }

    SectionLabel {
        visible: AccountSettings.available
        text: "Votre compte"
    }

    SettingsGroup {
        SettingRow {
            visible: AccountSettings.available
            title: "Nom complet"
            description: "Affiché à la connexion et sur l’écran de verrouillage."

            NTextField {
                id: realName

                width: 220
                inCard: true
                text: page.me.realName ?? ""
                placeholderText: page.me.userName ?? ""
                Accessible.name: "Nom complet"
                onEditingFinished: {
                    if (text.trim() !== (page.me.realName ?? ""))
                        AccountSettings.setRealName(page.me.path, text)
                }
            }
        }

        SettingRow {
            visible: AccountSettings.available
            divider: true
            title: "Mot de passe"
            description: "Le mot de passe d’un administrateur sera demandé."

            NButton {
                text: "Changer…"
                onClicked: passwordDialog.edit(page.me)
            }
        }

        SettingRow {
            title: "Verrouiller la session"
            description: "Revenir à l’écran de verrouillage."
            divider: AccountSettings.available

            NButton {
                text: "Verrouiller"
                enabled: PowerControl.canLock
                onClicked: PowerControl.lock()
            }
        }
    }

    SectionLabel {
        visible: AccountSettings.available
        text: "Autres comptes"
    }

    SettingsGroup {
        visible: AccountSettings.available

        Repeater {
            model: page.others

            delegate: SettingRow {
                id: userRow

                required property var modelData
                required property int index

                divider: index > 0
                title: modelData.realName || modelData.userName
                description: modelData.userName + " · "
                    + (modelData.admin ? "Administrateur" : "Utilisateur standard")
                    + (modelData.locked ? " · désactivé" : "")
                leading: Component {
                    Avatar {
                        user: userRow.modelData
                        size: 36
                    }
                }

                NButton {
                    text: "Gérer"
                    onClicked: userDialog.edit(userRow.modelData)
                }
            }
        }

        SettingRow {
            divider: page.others.length > 0
            title: page.others.length > 0 ? "Ajouter un compte" : "Aucun autre compte"
            description: "Chaque personne retrouve ses fichiers et ses réglages."
            iconName: "list-add-user-symbolic"

            NButton {
                text: "Ajouter…"
                enabled: !AccountSettings.busy
                onClicked: newUserDialog.start()
            }
        }
    }

    FileDialog {
        id: pictureDialog

        title: "Choisir une photo"
        nameFilters: [ "Images (*.png *.jpg *.jpeg *.webp *.avif *.jxl *.bmp)" ]
        onAccepted: AccountSettings.setPicture(page.me.path, selectedFile)
    }

    PasswordDialog { id: passwordDialog }
    NewUserDialog { id: newUserDialog }
    UserDialog {
        id: userDialog

        onPasswordRequested: user => passwordDialog.edit(user)
    }
}
