pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiFiles

// Menu d'un emplacement de la barre latérale (dossier, corbeille, disque)
NMenu {
    id: volumeMenu

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    property url url
    property bool isTrash
    property string udi
    property bool mounted
    property bool canEject
    readonly property bool device: udi !== ""

    NMenuItem {
        text: qsTr("Ouvrir")
        visible: volumeMenu.mounted
        onTriggered: volumeMenu.host.directory?.openFolder(volumeMenu.url)
    }
    NMenuItem {
        text: qsTr("Ouvrir dans une nouvelle vue")
        visible: volumeMenu.mounted
        enabled: volumeMenu.host.paneCount < 4
        onTriggered: volumeMenu.host.openInNewPane(volumeMenu.url)
    }
    NMenuItem {
        text: qsTr("Vider la corbeille…")
        visible: volumeMenu.isTrash
        enabled: !FileActions.busy
        onTriggered: volumeMenu.host.askEmptyTrash()
    }
    FileMenuSeparator { visible: volumeMenu.device }
    NMenuItem {
        text: qsTr("Monter")
        visible: volumeMenu.device && !volumeMenu.mounted
        onTriggered: volumeMenu.host.mountDevice(volumeMenu.udi)
    }
    NMenuItem {
        text: qsTr("Démonter")
        visible: volumeMenu.device && volumeMenu.mounted
        enabled: !FileActions.busy
        onTriggered: FileActions.manageDevice(volumeMenu.udi, FileActions.UnmountDevice)
    }
    NMenuItem {
        text: qsTr("Retirer en toute sécurité")
        visible: volumeMenu.canEject
        enabled: !FileActions.busy
        onTriggered: FileActions.manageDevice(volumeMenu.udi, FileActions.EjectDevice)
    }
}
