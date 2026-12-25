import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// « menu » : ce qui ne sert pas à chaque rangée
NMenu {
    id: menu

    required property DirectoryModel listing
    // Dans un dossier (corbeille comprise), et un dossier où l'on peut écrire
    property bool inFolder: false
    property bool fileFolder: false
    // En étalage, « par date » range par moments au lieu de trier
    property bool shelved: false
    property bool byTime: false

    signal byTimeRequested(bool byTime)
    signal newThing(string kind)
    signal goRequested()
    signal serverRequested()
    signal transfersRequested()
    signal emptyTrashRequested()

    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

    NMenuItem {
        text: qsTr("Nouveau dossier")
        enabled: menu.fileFolder && !FileActions.busy
        onTriggered: menu.newThing("folder")
    }
    NMenuItem {
        text: qsTr("Nouveau fichier")
        enabled: menu.fileFolder && !FileActions.busy
        onTriggered: menu.newThing("file")
    }
    NMenuItem {
        text: qsTr("Coller")
        enabled: menu.fileFolder && FileActions.canPaste && FileActions.canStartTransfer
        onTriggered: FileActions.paste(menu.listing.folder)
    }
    NMenuItem {
        text: qsTr("Annuler la dernière action")
        enabled: FileActions.canUndo
        onTriggered: FileActions.undo()
    }
    NMenuItem {
        text: menu.shelved ? qsTr("Ranger par date") : qsTr("Trier par date")
        enabled: menu.inFolder
        checkable: true
        checked: menu.shelved ? menu.byTime : menu.listing.sortColumn === DirectoryModel.Modified
        onTriggered: {
            if (menu.shelved)
                menu.byTimeRequested(checked)
            else
                menu.listing.sortBy(checked ? DirectoryModel.Modified : DirectoryModel.Name, checked)
        }
    }
    NMenuItem {
        text: qsTr("Montrer les fichiers cachés")
        enabled: menu.inFolder
        checkable: true
        checked: menu.listing.showHidden
        onTriggered: menu.listing.showHidden = checked
    }
    NMenuItem {
        text: qsTr("Aller à…")
        onTriggered: menu.goRequested()
    }
    NMenuItem {
        text: qsTr("Se connecter à un serveur…")
        onTriggered: menu.serverRequested()
    }
    NMenuItem {
        text: qsTr("Ouvrir un terminal ici")
        enabled: menu.inFolder && menu.listing.local
        onTriggered: FileActions.openTerminal(menu.listing.folder)
    }
    NMenuItem {
        text: qsTr("Transferts en cours (%1)").arg(FileActions.transfers.length)
        visible: FileActions.transfers.length > 0
        height: visible ? implicitHeight : 0
        onTriggered: menu.transfersRequested()
    }
    NMenuItem {
        text: qsTr("Ouvrir les clés en les branchant")
        checkable: true
        checked: FileActions.autoMount
        onTriggered: FileActions.autoMount = checked
    }
    NMenuItem {
        text: qsTr("Vider la corbeille")
        onTriggered: menu.emptyTrashRequested()
    }
}
