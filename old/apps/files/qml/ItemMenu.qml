pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiFiles

// Clic droit sur un fichier ou une sélection
NMenu {
    id: itemMenu

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    property url target
    property var targets: []
    property string itemName
    property bool isDirectory
    property DirectoryModel source
    readonly property bool inTrash: !!source && source.inTrash
    readonly property bool local: !!source && source.local
    readonly property bool atTrashRoot: inTrash && source.folder.toString() === FileActions.trashUrl.toString()

    NMenuItem {
        text: qsTr("Ouvrir")
        enabled: itemMenu.targets.length === 1
        onTriggered: {
            if (itemMenu.isDirectory)
                itemMenu.source?.openFolder(itemMenu.target)
            else
                FileActions.openFile(itemMenu.target)
        }
    }
    NMenuItem {
        text: qsTr("Ouvrir avec…")
        visible: !itemMenu.isDirectory && (itemMenu.local || itemMenu.inTrash)
        enabled: itemMenu.targets.length === 1
        onTriggered: itemMenu.host.openWith(itemMenu.target, itemMenu.itemName)
    }
    NMenuItem {
        text: qsTr("Ouvrir dans Nashi Terminal")
        visible: itemMenu.isDirectory && itemMenu.local
        enabled: itemMenu.targets.length === 1
        onTriggered: FileActions.openTerminal(itemMenu.target)
    }
    NMenuItem {
        text: qsTr("Copier")
        visible: !itemMenu.inTrash
        onTriggered: FileActions.copyToClipboard(itemMenu.targets, false)
    }
    NMenuItem {
        text: qsTr("Couper")
        visible: !itemMenu.inTrash
        onTriggered: FileActions.copyToClipboard(itemMenu.targets, true)
    }
    NMenuItem {
        text: qsTr("Renommer…")
        visible: !itemMenu.inTrash
        enabled: !FileActions.busy && itemMenu.targets.length === 1
        onTriggered: itemMenu.host.rename(itemMenu.target, itemMenu.itemName)
    }
    FileMenuSeparator { visible: !itemMenu.inTrash }
    NMenuItem {
        text: qsTr("Compresser…")
        visible: itemMenu.local
        enabled: itemMenu.targets.length > 0
        onTriggered: FileActions.compress(itemMenu.targets)
    }
    NMenuItem {
        text: qsTr("Extraire…")
        visible: itemMenu.local && !itemMenu.isDirectory && itemMenu.targets.length === 1
            && FileActions.isArchive(itemMenu.target)
        onTriggered: FileActions.extractArchive(itemMenu.target)
    }
    NMenuItem {
        text: qsTr("Mettre à la corbeille…")
        visible: itemMenu.local
        enabled: !FileActions.busy
        onTriggered: itemMenu.host.trash(itemMenu.targets, itemMenu.itemName)
    }
    NMenuItem {
        text: qsTr("Restaurer")
        visible: itemMenu.atTrashRoot
        enabled: !FileActions.busy
        onTriggered: FileActions.restore(itemMenu.targets)
    }
    NMenuItem {
        text: qsTr("Supprimer définitivement…")
        enabled: !FileActions.busy && itemMenu.targets.length > 0
        onTriggered: itemMenu.host.confirmDelete(itemMenu.targets, itemMenu.itemName)
    }
    FileMenuSeparator { visible: itemMenu.local }
    NMenuItem {
        text: qsTr("Propriétés…")
        visible: itemMenu.local
        onTriggered: itemMenu.host.showProperties(itemMenu.targets)
    }
}
