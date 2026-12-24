import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Créer un compte : nom, identifiant, mot de passe, type
NDialog {
    id: dialog

    // Identifiant modifié à la main : ne plus le déduire du nom
    property bool userNameEdited: false
    readonly property string userNameProblem: AccountSettings.checkUserName(userName.text)
    readonly property bool taken: AccountSettings.users.some(user => user.userName === userName.text)
    readonly property bool matches: password.text === confirm.text
    readonly property bool valid: userNameProblem === "" && !taken
        && password.text.length > 0 && matches

    function start() {
        realName.text = ""
        userName.text = ""
        password.text = ""
        confirm.text = ""
        admin.checked = false
        userNameEdited = false
        open()
        realName.forceActiveFocus()
    }

    function save() {
        if (!valid)
            return
        AccountSettings.createUser(userName.text, realName.text, password.text, admin.checked)
        password.text = ""
        confirm.text = ""
        close()
    }

    title: qsTr("Nouveau compte")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, parent ? parent.width - 40 : 480)

    contentItem: ColumnLayout {
        spacing: 10

        NTextField {
            id: realName

            Layout.fillWidth: true
            inCard: true
            placeholderText: qsTr("Nom complet")
            Accessible.name: qsTr("Nom complet")
            onTextEdited: {
                if (!dialog.userNameEdited)
                    userName.text = AccountSettings.suggestUserName(text)
            }
        }

        NTextField {
            id: userName

            Layout.fillWidth: true
            inCard: true
            placeholderText: qsTr("Nom d’utilisateur")
            Accessible.name: qsTr("Nom d’utilisateur")
            onTextEdited: dialog.userNameEdited = true
        }

        Text {
            Layout.fillWidth: true

            visible: userName.text !== ""
            text: dialog.taken ? qsTr("Ce nom d’utilisateur est déjà pris.")
                : dialog.userNameProblem !== "" ? dialog.userNameProblem
                : qsTr("Le dossier personnel sera %1.").arg("/home/" + userName.text)
            color: dialog.taken || dialog.userNameProblem !== "" ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
        }

        NTextField {
            id: password

            Layout.fillWidth: true
            Layout.topMargin: 4
            inCard: true
            echoMode: TextInput.Password
            placeholderText: qsTr("Mot de passe")
            Accessible.name: qsTr("Mot de passe")
            onAccepted: confirm.forceActiveFocus()
        }

        NTextField {
            id: confirm

            Layout.fillWidth: true
            inCard: true
            echoMode: TextInput.Password
            placeholderText: qsTr("Confirmer le mot de passe")
            Accessible.name: qsTr("Confirmer le mot de passe")
            onAccepted: dialog.save()
        }

        Text {
            Layout.fillWidth: true

            visible: !dialog.matches && confirm.text !== ""
            text: qsTr("Les deux mots de passe sont différents.")
            color: Theme.dangerColor
            font.pixelSize: Theme.scaled(13)
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: qsTr("Administrateur")
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(13)
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Peut installer des logiciels et gérer les autres comptes.")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(13)
                    wrapMode: Text.WordWrap
                }
            }
            NSwitch {
                id: admin

                Accessible.name: qsTr("Administrateur")
                onToggled: value => checked = value
            }
        }
    }

    footer: Item {
        implicitHeight: 58

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: parent.top
            spacing: 8

            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: qsTr("Créer")
                enabled: dialog.valid
                onClicked: dialog.save()
            }
        }
    }
}
