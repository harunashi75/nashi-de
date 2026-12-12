pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiFiles

// Menu de l'app : vues, dossier actif et réglages
NMenu {
    id: folderMenu

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    // Fenêtre à part (comme son sous-menu) : peut sortir de la fenêtre de l'app
    popupType: Popup.Window
    // Un appui sur le bouton ne ferme pas : son clic s'en charge
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
    onClosed: viewMenu.close()

    NMenuItem {
        text: qsTr("Ajouter une vue")
        enabled: folderMenu.host.paneCount < 4
        onTriggered: folderMenu.host.setPaneCount(folderMenu.host.paneCount + 1)
    }
    NMenuItem {
        text: qsTr("Vue unique")
        enabled: folderMenu.host.paneCount > 1
        onTriggered: folderMenu.host.setPaneCount(1)
    }
    FileMenuSeparator {}
    NMenuItem {
        text: qsTr("Nouveau dossier")
        enabled: folderMenu.host.fileFolder && !FileActions.busy
        onTriggered: folderMenu.host.newEntry(folderMenu.host.directory.folder, false)
    }
    NMenuItem {
        text: qsTr("Se connecter à un serveur…")
        enabled: !!folderMenu.host.directory
        onTriggered: folderMenu.host.askServer()
    }
    NMenuItem {
        text: qsTr("Ouvrir un dossier…")
        enabled: !!folderMenu.host.directory
        onTriggered: folderMenu.host.chooseFolder()
    }
    NMenuItem {
        text: qsTr("Actualiser")
        onTriggered: folderMenu.host.reloadPanes()
    }
    FileMenuSeparator {}
    NMenuItem {
        text: qsTr("Annuler la dernière opération")
        enabled: FileActions.canUndo
        onTriggered: FileActions.undo()
    }
    NMenuItem {
        text: qsTr("Coller")
        enabled: folderMenu.host.fileFolder && FileActions.canPaste && FileActions.canStartTransfer
        onTriggered: FileActions.paste(folderMenu.host.directory.folder)
    }
    NMenuItem {
        text: qsTr("Afficher les fichiers cachés")
        checkable: true
        enabled: folderMenu.host.fileFolder
        checked: folderMenu.host.fileFolder && folderMenu.host.directory.showHidden
        onTriggered: folderMenu.host.directory.showHidden = checked
    }
    NMenuItem {
        text: qsTr("Afficher les miniatures")
        checkable: true
        enabled: !!folderMenu.host.current
        checked: !!folderMenu.host.current && folderMenu.host.current.showPreviews
        onTriggered: folderMenu.host.current.showPreviews = checked
    }
    ViewMenu {
        id: viewMenu

        host: folderMenu.host
    }
    NMenuItem {
        text: qsTr("Ouvrir dans Nashi Terminal")
        enabled: folderMenu.host.localFolder
        onTriggered: FileActions.openTerminal(folderMenu.host.directory.folder)
    }
    NMenuItem {
        text: qsTr("Monter les supports au branchement")
        checkable: true
        checked: FileActions.autoMount
        onTriggered: FileActions.autoMount = checked
    }
    NMenuItem {
        text: qsTr("Vider la corbeille…")
        visible: !!folderMenu.host.directory && folderMenu.host.directory.inTrash
        enabled: !FileActions.busy
        onTriggered: folderMenu.host.askEmptyTrash()
    }
}
