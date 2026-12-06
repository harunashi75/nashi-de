pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit

// Détails et actions du volume choisi
NCard {
    id: card

    required property var client
    required property var volume
    required property var drive

    signal mountRequested()
    signal unmountRequested()
    signal openRequested()
    signal renameRequested()
    signal formatRequested()
    signal checkRequested()
    signal repairRequested()
    signal deleteRequested()
    signal createRequested()

    readonly property bool free: volume.free === true
    readonly property bool locked: client.busy
    readonly property bool inUse: volume.system === true
    readonly property bool isPartition: volume.kind === "partition"
    readonly property string title: free ? qsTr("Espace libre")
        : (volume.label || volume.name || (isPartition ? qsTr("Partition %1").arg(volume.number) : qsTr("Volume")))

    spacing: 12

    RowLayout {
        Layout.fillWidth: true

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: card.title
            color: Theme.textColor
            font.pixelSize: 16
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            textFormat: Text.PlainText
            text: card.client.formatSize(card.volume.size)
            color: Theme.mutedTextColor
            font.pixelSize: 13
        }
    }

    // Occupation
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 8
        radius: 4
        visible: !card.free && card.volume.total > 0
        color: Theme.surfaceHoverColor

        Rectangle {
            width: parent.width * Math.min(1, Math.max(0, card.volume.used / card.volume.total))
            height: parent.height
            radius: 4
            color: Theme.accentColor
        }
    }
    Text {
        Layout.fillWidth: true
        visible: !card.free && card.volume.total > 0
        text: qsTr("%1 utilisés · %2 libres").arg(card.client.formatSize(card.volume.used))
            .arg(card.client.formatSize(card.volume.total - card.volume.used))
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
    }

    GridLayout {
        Layout.fillWidth: true
        columns: width > 520 ? 4 : 2
        columnSpacing: 16
        rowSpacing: 10
        visible: !card.free

        Repeater {
            model: [
                { name: qsTr("Appareil"), value: card.volume.device ?? "" },
                { name: qsTr("Système de fichiers"), value: card.volume.fs || (card.volume.usage === "crypto" ? qsTr("Chiffré") : qsTr("Aucun")) },
                { name: qsTr("Type"), value: card.volume.typeName ?? "" },
                { name: qsTr("Monté sur"), value: card.volume.mounted ? card.volume.mountPoint : (card.volume.swap ? qsTr("Swap actif") : qsTr("Non monté")) },
                { name: "UUID", value: card.volume.uuid ?? "" },
                { name: qsTr("Lecture seule"), value: card.volume.readOnly ? qsTr("Oui") : "" }
            ].filter(item => item.value !== "")

            ColumnLayout {
                id: cell

                required property var modelData

                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 1

                Text {
                    text: cell.modelData.name
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontCaption
                }
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: cell.modelData.value
                    color: Theme.textColor
                    font.pixelSize: 13
                    elide: Text.ElideMiddle
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true
        visible: card.inUse
        text: qsTr("Ce volume sert au système en marche : le démonter, le formater ou le supprimer est bloqué.")
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
        wrapMode: Text.Wrap
    }

    Flow {
        Layout.fillWidth: true
        spacing: 8

        NButton {
            visible: card.free
            primary: true
            enabled: !card.locked
            text: qsTr("Créer une partition…")
            onClicked: card.createRequested()
        }
        NButton {
            visible: !card.free && card.volume.hasFilesystem && card.volume.mounted
            primary: true
            text: qsTr("Ouvrir")
            onClicked: card.openRequested()
        }
        NButton {
            visible: !card.free && card.volume.hasFilesystem && !card.volume.mounted
            primary: true
            enabled: !card.locked
            text: qsTr("Monter")
            onClicked: card.mountRequested()
        }
        NButton {
            visible: !card.free && card.volume.hasFilesystem && card.volume.mounted
            enabled: !card.locked && !card.inUse
            text: qsTr("Démonter")
            onClicked: card.unmountRequested()
        }
        NButton {
            visible: !card.free && card.volume.hasFilesystem
            enabled: !card.locked
            text: qsTr("Renommer…")
            onClicked: card.renameRequested()
        }
        NButton {
            visible: !card.free
            enabled: !card.locked && !card.inUse
            text: qsTr("Formater…")
            onClicked: card.formatRequested()
        }
        NButton {
            visible: !card.free && card.volume.hasFilesystem
            enabled: !card.locked
            text: qsTr("Vérifier")
            onClicked: card.checkRequested()
        }
        NButton {
            visible: !card.free && card.volume.hasFilesystem
            enabled: !card.locked && !card.inUse
            text: qsTr("Réparer")
            onClicked: card.repairRequested()
        }
        NButton {
            visible: !card.free && card.isPartition
            enabled: !card.locked && !card.inUse
            text: qsTr("Supprimer la partition…")
            onClicked: card.deleteRequested()
        }
    }
}
