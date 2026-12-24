import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Supprimer pour de bon : le bouton choisi d'emblée est « Annuler »
NDialog {
    id: dialog

    property var targets: []
    property string itemName

    function ask(urls, name) {
        if (urls.length === 0)
            return
        targets = urls
        itemName = name
        open()
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 420)
    modal: true
    title: qsTr("Supprimer définitivement")
    standardButtons: Dialog.Ok | Dialog.Cancel
    onOpened: {
        standardButton(Dialog.Ok).text = qsTr("Supprimer")
        standardButton(Dialog.Cancel).forceActiveFocus()
    }
    onAccepted: {
        const urls = targets
        targets = []
        FileActions.deletePermanently(urls)
    }
    onRejected: targets = []
    // Mesuré une fois ouvert : fermé, sa largeur nulle ferait boucler la hauteur
    contentItem: Item {
        implicitHeight: dialog.visible ? deleteText.implicitHeight : 0

        Text {
            id: deleteText

            width: parent.width
            textFormat: Text.PlainText
            text: dialog.targets.length === 1
                ? qsTr("Supprimer définitivement « %1 » ? Cette action est irréversible.").arg(dialog.itemName)
                : qsTr("Supprimer définitivement %n élément(s) ? Cette action est irréversible.", "", dialog.targets.length)
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }
}
