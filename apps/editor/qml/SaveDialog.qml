import QtQuick
import QtQuick.Controls
import NashiKit

// Enregistrer avant de fermer ?
NDialog {
    id: dialog

    // Le document dont on parle
    property string name: ""

    // « save », « discard » ou « cancel »
    signal decided(string choice)

    function decide(choice) {
        close()
        decided(choice)
    }

    modal: true
    title: qsTr("Enregistrer les modifications ?")

    contentItem: Text {
        textFormat: Text.PlainText
        text: dialog.name !== "" ? qsTr("« %1 » a des modifications qui ne sont pas enregistrées.").arg(dialog.name) : ""
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled(13)
        wrapMode: Text.Wrap
    }

    footer: Item {
        implicitHeight: 54

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: parent.top
            spacing: 8

            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.decide("cancel")
            }
            NButton {
                text: qsTr("Ne pas enregistrer")
                onClicked: dialog.decide("discard")
            }
            NButton {
                primary: true
                text: qsTr("Enregistrer")
                onClicked: dialog.decide("save")
            }
        }
    }
}
