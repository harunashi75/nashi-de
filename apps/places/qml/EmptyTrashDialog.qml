import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Vider la corbeille
NDialog {
    id: dialog

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 385)
    modal: true
    title: qsTr("Vider la corbeille")
    standardButtons: Dialog.Ok | Dialog.Cancel
    onAccepted: FileActions.emptyTrash()
    // Mesuré une fois ouvert : fermé, sa largeur nulle ferait boucler la hauteur
    contentItem: Item {
        implicitHeight: dialog.visible ? emptyText.implicitHeight : 0

        Text {
            id: emptyText

            width: parent.width
            text: qsTr("Supprimer définitivement tous les éléments de la corbeille ?")
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }
}
