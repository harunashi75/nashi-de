import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Le compte : des lignes soulignées, leur nom en pâle devant
ColumnLayout {
    id: page

    required property InstallChoices choices

    spacing: 0

    component FieldName: Text {
        Layout.column: 0
        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }
    component Problem: Text {
        Layout.column: 1
        Layout.maximumWidth: 300
        visible: text !== ""
        color: Theme.dangerColor
        font.pixelSize: Theme.scaled(13)
        wrapMode: Text.WordWrap
    }

    GridLayout {
        Layout.alignment: Qt.AlignHCenter
        columns: 2
        columnSpacing: 22
        rowSpacing: 6

        FieldName { Layout.row: 0; text: qsTr("nom") }
        NTextField {
            Layout.row: 0
            Layout.column: 1
            Layout.preferredWidth: 300
            text: page.choices.fullName
            placeholderText: qsTr("Camille Martin")
            Accessible.name: qsTr("Nom complet")
            onTextEdited: {
                page.choices.fullName = text
                if (!page.choices.usernameEdited)
                    page.choices.username = Installer.suggestUsername(text)
                if (!page.choices.hostnameEdited)
                    page.choices.hostname = Installer.suggestHostname(page.choices.username)
            }
        }

        FieldName { Layout.row: 1; text: qsTr("identifiant") }
        NTextField {
            Layout.row: 1
            Layout.column: 1
            Layout.preferredWidth: 300
            text: page.choices.username
            Accessible.name: qsTr("Nom d’utilisateur")
            onTextEdited: {
                page.choices.username = text
                page.choices.usernameEdited = true
                if (!page.choices.hostnameEdited)
                    page.choices.hostname = Installer.suggestHostname(text)
            }
        }
        Problem {
            Layout.row: 2
            text: page.choices.username !== "" ? page.choices.usernameProblem : ""
        }

        FieldName { Layout.row: 3; text: qsTr("ordinateur") }
        NTextField {
            Layout.row: 3
            Layout.column: 1
            Layout.preferredWidth: 300
            text: page.choices.hostname
            Accessible.name: qsTr("Nom de l’ordinateur")
            onTextEdited: {
                page.choices.hostname = text
                page.choices.hostnameEdited = true
            }
        }
        Problem {
            Layout.row: 4
            text: page.choices.hostname !== "" ? page.choices.hostnameProblem : ""
        }

        FieldName { Layout.row: 5; text: qsTr("mot de passe") }
        NTextField {
            Layout.row: 5
            Layout.column: 1
            Layout.preferredWidth: 300
            echoMode: TextInput.Password
            text: page.choices.password
            Accessible.name: qsTr("Mot de passe")
            onTextEdited: page.choices.password = text
            onActiveFocusChanged: page.choices.secretTyping = activeFocus
        }

        FieldName { Layout.row: 6; text: qsTr("encore") }
        NTextField {
            Layout.row: 6
            Layout.column: 1
            Layout.preferredWidth: 300
            echoMode: TextInput.Password
            text: page.choices.confirmation
            Accessible.name: qsTr("Confirmer le mot de passe")
            onTextEdited: page.choices.confirmation = text
            onActiveFocusChanged: page.choices.secretTyping = activeFocus
        }
        Problem {
            Layout.row: 7
            text: page.choices.confirmation !== "" && !page.choices.passwordsMatch
                ? qsTr("Les deux mots de passe sont différents.") : ""
        }
    }

    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 22
        spacing: 14

        Text {
            text: qsTr("ouvrir la session sans mot de passe")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)
        }
        NSwitch {
            checked: page.choices.autologin
            Accessible.name: qsTr("Ouvrir la session automatiquement")
            onToggled: value => page.choices.autologin = value
        }
    }
    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        visible: page.choices.autologin
        text: qsTr("Le mot de passe reste demandé pour administrer l’ordinateur.")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    Item { Layout.fillHeight: true }
}
