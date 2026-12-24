import QtQuick
import QtQuick.Controls
import NashiKit

// Menu de l'app (maquette : .app-menu)
NMenu {
    id: menu

    // La fenêtre (Main.qml) et ses réglages gardés
    required property var host
    required property var saved

    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

    NMenuItem { text: qsTr("Nouveau fichier"); onTriggered: menu.host.newDocument() }
    NMenuItem { text: qsTr("Ouvrir un fichier…"); onTriggered: menu.host.askOpen() }
    NMenuItem { text: qsTr("Ouvrir un dossier…"); onTriggered: menu.host.askFolder() }
    NMenuItem { text: qsTr("Enregistrer"); enabled: menu.host.view !== null; onTriggered: menu.host.save(menu.host.view) }
    NMenuItem { text: qsTr("Enregistrer sous…"); enabled: menu.host.view !== null; onTriggered: menu.host.saveAs(menu.host.view) }
    NMenuItem { text: qsTr("Fermer ce fichier"); enabled: menu.host.view !== null; onTriggered: menu.host.closeTab(menu.host.current) }
    NMenuItem { text: qsTr("Fichiers ouverts…"); onTriggered: menu.host.openPalette("files") }
    NMenuItem { text: qsTr("Chercher"); enabled: menu.host.view !== null; onTriggered: menu.host.askSearch() }
    NMenuItem { text: qsTr("Aller à la ligne…"); enabled: menu.host.view !== null; onTriggered: menu.host.askLine() }
    NMenuItem { text: qsTr("Palette de commandes…"); onTriggered: menu.host.openPalette("commands") }
    NMenuItem {
        text: qsTr("Le dossier à côté")
        checkable: true
        checked: menu.saved.projectShown
        onTriggered: menu.saved.projectShown = !menu.saved.projectShown
    }
    NMenuItem {
        text: qsTr("Retour à la ligne")
        checkable: true
        checked: menu.saved.wordWrap
        onTriggered: menu.saved.wordWrap = !menu.saved.wordWrap
    }
    NMenuItem {
        text: qsTr("Minicarte")
        checkable: true
        checked: menu.saved.minimap
        onTriggered: menu.saved.minimap = !menu.saved.minimap
    }
    NMenuItem {
        text: qsTr("Fichiers cachés")
        checkable: true
        checked: menu.saved.showHidden
        onTriggered: menu.saved.showHidden = !menu.saved.showHidden
    }
}
