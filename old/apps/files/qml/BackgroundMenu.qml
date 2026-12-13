pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiFiles

// Clic droit dans le vide d'une vue
NMenu {
    id: backgroundMenu

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    property url folder
    property bool inTrash
    property bool local

    NMenuItem {
        text: qsTr("Nouveau fichier…")
        visible: !backgroundMenu.inTrash
        enabled: !FileActions.busy
        onTriggered: backgroundMenu.host.newEntry(backgroundMenu.folder, true)
    }
    NMenuItem {
        text: qsTr("Nouveau dossier…")
        visible: !backgroundMenu.inTrash
        enabled: !FileActions.busy
        onTriggered: backgroundMenu.host.newEntry(backgroundMenu.folder, false)
    }
    NMenuItem {
        text: qsTr("Coller")
        visible: !backgroundMenu.inTrash
        enabled: FileActions.canPaste && FileActions.canStartTransfer
        onTriggered: FileActions.paste(backgroundMenu.folder)
    }
    NMenuItem {
        text: qsTr("Ouvrir dans Nashi Terminal")
        visible: backgroundMenu.local
        onTriggered: FileActions.openTerminal(backgroundMenu.folder)
    }
    NMenuItem {
        text: qsTr("Propriétés…")
        visible: backgroundMenu.local
        onTriggered: backgroundMenu.host.showProperties([backgroundMenu.folder])
    }
    NMenuItem {
        text: qsTr("Vider la corbeille…")
        visible: backgroundMenu.inTrash
        enabled: !FileActions.busy
        onTriggered: backgroundMenu.host.askEmptyTrash()
    }
}
