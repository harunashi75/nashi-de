import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Nouveau mot de passe d'un compte ; polkit demande ensuite celui d'un
// administrateur
NDialog {
    id: dialog

    property var user: ({})
    readonly property bool matches: password.text === confirm.text
    readonly property bool valid: password.text.length > 0 && matches

    function edit(target) {
        user = target
        password.text = ""
        confirm.text = ""
        open()
        password.forceActiveFocus()
    }

    function save() {
        if (!valid)
            return
        AccountSettings.setPassword(user.path, password.text)
        password.text = ""
        confirm.text = ""
        close()
    }

    title: qsTr("Mot de passe de %1").arg(user.realName || user.userName || "")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(440, parent ? parent.width - 40 : 440)

    contentItem: ColumnLayout {
        spacing: 10

        NTextField {
            id: password

            Layout.fillWidth: true
            inCard: true
            echoMode: TextInput.Password
            placeholderText: qsTr("Nouveau mot de passe")
            Accessible.name: qsTr("Nouveau mot de passe")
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

            text: !dialog.matches && confirm.text !== "" ? qsTr("Les deux mots de passe sont différents.")
                : qsTr("Le mot de passe d’un administrateur vous sera demandé.")
            color: !dialog.matches && confirm.text !== "" ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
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
                text: qsTr("Changer")
                enabled: dialog.valid
                onClicked: dialog.save()
            }
        }
    }
}
