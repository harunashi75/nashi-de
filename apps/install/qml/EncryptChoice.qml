import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Chiffrer la partition du système : une phrase secrète, demandée à chaque démarrage
ColumnLayout {
    id: page

    required property InstallChoices choices

    readonly property bool different: choices.passphraseConfirmation !== "" && choices.passphrase !== choices.passphraseConfirmation

    spacing: 4

    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.fillWidth: false
        Layout.topMargin: 10
        spacing: 14

        Text {
            text: qsTr("chiffrer le système")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)
        }
        NSwitch {
            checked: page.choices.encrypt
            Accessible.name: qsTr("Chiffrer le système")
            onToggled: value => page.choices.encrypt = value
        }
    }

    GridLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        visible: page.choices.encrypt
        columns: 2
        columnSpacing: 22
        rowSpacing: 4

        Text {
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            text: qsTr("phrase secrète")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
        NTextField {
            Layout.preferredWidth: 280
            echoMode: TextInput.Password
            text: page.choices.passphrase
            Accessible.name: qsTr("Phrase secrète du chiffrement")
            onTextEdited: page.choices.passphrase = text
            onActiveFocusChanged: page.choices.secretTyping = activeFocus
        }
        Text {
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            text: qsTr("encore")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
        NTextField {
            Layout.preferredWidth: 280
            echoMode: TextInput.Password
            text: page.choices.passphraseConfirmation
            Accessible.name: qsTr("Confirmer la phrase secrète")
            onTextEdited: page.choices.passphraseConfirmation = text
            onActiveFocusChanged: page.choices.secretTyping = activeFocus
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        Layout.maximumWidth: 460
        visible: page.choices.encrypt
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: page.different
            ? qsTr("Les deux phrases sont différentes.")
            : page.choices.passphrase !== "" && page.choices.passphrase.length < 8
                ? qsTr("Courte : 8 caractères ou plus la rendent difficile à deviner.")
                : qsTr("Demandée à chaque démarrage, avant tout le reste. Perdue, tes fichiers le sont aussi : je ne peux pas la retrouver.")
        color: page.different
            ? Theme.dangerColor : Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }
}
