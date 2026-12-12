pragma ComponentBehavior: Bound

import QtQuick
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
        title: qsTr("Compte")
        subtitle: qsTr("Votre profil et les autres comptes de l’ordinateur")
    }

    ErrorBanner { id: errorBanner }

    Connections {
        target: AccountSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    Text {
        Layout.fillWidth: true

        visible: !AccountSettings.available
        text: qsTr("Le service des comptes (AccountsService) ne répond pas : seul le verrouillage est disponible.")
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    // Profil (maquette : .ns-brand)
    OrbitCard {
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
                    Accessible.name: qsTr("Changer la photo")
                    onClicked: pictureDialog.openFor("open", "")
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
                        + (page.me.admin ? qsTr("Administrateur") : qsTr("Utilisateur standard"))
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
            }
        }
    }

    SectionLabel {
        visible: AccountSettings.available
        text: qsTr("Votre compte")
    }

    SettingsGroup {
        SettingRow {
            visible: AccountSettings.available
            title: qsTr("Nom complet")
            description: qsTr("Affiché à la connexion et sur l’écran de verrouillage.")

            NTextField {
                id: realName

                width: 220
                inCard: true
                text: page.me.realName ?? ""
                placeholderText: page.me.userName ?? ""
                Accessible.name: qsTr("Nom complet")
                onEditingFinished: {
                    if (text.trim() !== (page.me.realName ?? ""))
                        AccountSettings.setRealName(page.me.path, text)
                }
            }
        }

        SettingRow {
            visible: AccountSettings.available
            divider: true
            title: qsTr("Mot de passe")
            description: qsTr("Le mot de passe d’un administrateur sera demandé.")

            NButton {
                text: qsTr("Changer…")
                onClicked: passwordDialog.edit(page.me)
            }
        }

        SettingRow {
            title: qsTr("Verrouiller la session")
            description: qsTr("Revenir à l’écran de verrouillage.")
            divider: AccountSettings.available

            NButton {
                text: qsTr("Verrouiller")
                enabled: PowerControl.canLock
                onClicked: PowerControl.lock()
            }
        }
    }

    SectionLabel {
        visible: AccountSettings.available
        text: qsTr("Autres comptes")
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
                    + (modelData.admin ? qsTr("Administrateur") : qsTr("Utilisateur standard"))
                    + (modelData.locked ? qsTr(" · désactivé") : "")
                leading: Component {
                    Avatar {
                        user: userRow.modelData
                        size: 36
                    }
                }

                NButton {
                    text: qsTr("Gérer")
                    onClicked: userDialog.edit(userRow.modelData)
                }
            }
        }

        SettingRow {
            divider: page.others.length > 0
            title: page.others.length > 0 ? qsTr("Ajouter un compte") : qsTr("Aucun autre compte")
            description: qsTr("Chaque personne retrouve ses fichiers et ses réglages.")
            iconName: "list-add-user-symbolic"

            NButton {
                text: qsTr("Ajouter…")
                enabled: !AccountSettings.busy
                onClicked: newUserDialog.start()
            }
        }
    }

    NFileDialog {
        id: pictureDialog

        title: qsTr("Choisir une photo")
        patterns: ["*.png", "*.jpg", "*.jpeg", "*.webp", "*.avif", "*.jxl", "*.bmp"]
        onChosenUrls: urls => AccountSettings.setPicture(page.me.path, urls[0])
    }

    PasswordDialog { id: passwordDialog }
    NewUserDialog { id: newUserDialog }
    UserDialog {
        id: userDialog

        onPasswordRequested: user => passwordDialog.edit(user)
    }
}
