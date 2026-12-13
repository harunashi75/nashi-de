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

    // Profil, en Calme : la photo, le nom en grand et léger, une phrase ;
    // « change la photo » est un mot, pas une pastille
    SettingsGroup {
        Layout.fillWidth: true

        visible: AccountSettings.available

        RowLayout {
            spacing: 18

            Item {
                implicitWidth: 60
                implicitHeight: 60

                Avatar {
                    anchors.fill: parent
                    user: page.me
                    size: 60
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
                    font.pixelSize: 22
                    font.weight: Font.Light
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
                Text {
                    topPadding: 4
                    text: qsTr("change la photo")
                    color: pictureArea.containsMouse || photoWordHover.hovered ? Theme.textColor : Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Changer la photo")
                    HoverHandler { id: photoWordHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: pictureDialog.openFor("open", "") }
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
