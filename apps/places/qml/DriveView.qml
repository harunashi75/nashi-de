pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Un disque : informations, volumes et actions sur le volume choisi
Flickable {
    id: view

    required property var client
    required property var drive

    // Clé du volume choisi : début et taille, stables d'un rafraîchissement à l'autre
    property string volumeKey: ""

    signal volumeAction(string action, var volume)
    signal driveAction(string action)

    readonly property var volumes: drive.volumes ?? []
    readonly property int volumeIndex: {
        for (let i = 0; i < volumes.length; ++i) {
            if (keyOf(volumes[i]) === volumeKey)
                return i
        }
        return -1
    }
    readonly property var volume: volumeIndex >= 0 ? volumes[volumeIndex] : null

    readonly property var kindNames: ({
        "ssd": "SSD", "hdd": qsTr("Disque dur"), "disk": qsTr("Disque"), "usb": qsTr("Clé ou disque USB"),
        "sd": qsTr("Carte mémoire"), "optical": qsTr("Lecteur optique"), "loop": qsTr("Image disque")
    })

    function keyOf(volume) {
        return volume.offset + ":" + volume.size + ":" + (volume.path ?? "")
    }

    function tableName(type) {
        return type === "gpt" ? "GPT" : type === "dos" ? "MBR (DOS)" : type === "" ? qsTr("Aucune") : type
    }

    function healthText() {
        const smart = drive.smart
        if (!smart || !smart.available)
            return ""
        const parts = [smart.failing ? qsTr("Défaillant") : qsTr("En bonne santé")]
        if (smart.temperature > 0)
            parts.push(smart.temperature + " °C")
        if (smart.hours > 0)
            parts.push(qsTr("%n h d’utilisation", "", smart.hours))
        return parts.join(" · ")
    }

    // Garder le choix tant que le volume existe ; sinon le premier
    onVolumesChanged: {
        if (volumeIndex < 0 && volumes.length > 0)
            volumeKey = keyOf(volumes[0])
    }
    onDriveChanged: {
        if (volumeIndex < 0 && volumes.length > 0)
            volumeKey = keyOf(volumes[0])
    }

    contentWidth: width
    contentHeight: column.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: NScrollBar {}

    NMenu {
        id: driveMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem {
            text: qsTr("Éjecter")
            enabled: view.drive.ejectable && !view.client.busy
            onTriggered: view.driveAction("eject")
        }
        NMenuItem {
            text: view.drive.kind === "usb" || view.drive.kind === "sd" ? qsTr("Retirer en toute sécurité") : qsTr("Éteindre le disque")
            enabled: view.drive.canPowerOff && !view.client.busy && !view.drive.system
            onTriggered: view.driveAction("powerOff")
        }
        NMenuItem {
            text: qsTr("Effacer et créer une table de partitions…")
            enabled: view.drive.mediaAvailable && !view.drive.system && !view.client.busy
            onTriggered: view.driveAction("createTable")
        }
        NMenuItem {
            text: qsTr("Actualiser")
            onTriggered: view.client.refresh()
        }
    }

    ColumnLayout {
        id: column

        width: view.width - 12
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: view.drive.name
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(22)
                    font.weight: Font.Light
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: [view.kindNames[view.drive.kind] ?? "", view.drive.device].filter(x => x !== "").join(" · ")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(13)
                    elide: Text.ElideRight
                }
            }
            NWindowButton {
                id: menuButton

                iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
                flat: true
                Accessible.name: qsTr("Actions du disque")
                onClicked: driveMenu.visible ? driveMenu.close()
                    : driveMenu.popup(menuButton, width - driveMenu.width, height + 8)
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: view.drive.mediaAvailable

            GridLayout {
                Layout.fillWidth: true
                columns: width > 520 ? 4 : 2
                columnSpacing: 16
                rowSpacing: 10

                Repeater {
                    model: [
                        { name: qsTr("Capacité"), value: view.client.formatSize(view.drive.size) },
                        { name: qsTr("Partitions"), value: view.tableName(view.drive.tableType) },
                        { name: qsTr("Interface"), value: view.drive.bus ? view.drive.bus.toUpperCase() : "" },
                        { name: qsTr("Modèle"), value: view.drive.model },
                        { name: qsTr("Numéro de série"), value: view.drive.serial },
                        { name: qsTr("Version"), value: view.drive.revision },
                        { name: qsTr("Santé (SMART)"), value: view.healthText(), health: true }
                    ].filter(item => item.value !== "")

                    ColumnLayout {
                        id: cell

                        required property var modelData

                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        spacing: 1

                        Text {
                            text: cell.modelData.name
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontCaption
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: cell.modelData.value
                            color: cell.modelData.health === true && view.drive.smart.failing
                                ? Theme.dangerColor : Theme.textColor
                            font.pixelSize: Theme.scaled(13)
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: !view.drive.mediaAvailable
            text: qsTr("Aucun support dans ce lecteur.")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
        }

        // Disque vierge
        ColumnLayout {
            Layout.fillWidth: true
            visible: view.drive.blank === true

            Text {
                Layout.fillWidth: true
                text: qsTr("Ce disque n’a ni table de partitions ni système de fichiers.")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
                wrapMode: Text.Wrap
            }
            NButton {
                primary: true
                enabled: !view.client.busy
                text: qsTr("crée une table de partitions…")
                onClicked: view.driveAction("createTable")
            }
        }

        Text {
            visible: view.volumes.length > 0
            Layout.topMargin: 8
            text: qsTr("volumes")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }

        VolumeBar {
            Layout.fillWidth: true
            visible: view.volumes.length > 0
            client: view.client
            volumes: view.volumes
            driveSize: view.drive.size
            currentIndex: view.volumeIndex
            onChosen: index => view.volumeKey = view.keyOf(view.volumes[index])
        }

        Loader {
            Layout.fillWidth: true
            active: view.volume !== null
            visible: active

            sourceComponent: VolumeDetails {
                client: view.client
                volume: view.volume ?? ({})
                drive: view.drive
                onMountRequested: view.volumeAction("mount", view.volume)
                onUnmountRequested: view.volumeAction("unmount", view.volume)
                onOpenRequested: view.volumeAction("open", view.volume)
                onRenameRequested: view.volumeAction("rename", view.volume)
                onFormatRequested: view.volumeAction("format", view.volume)
                onCheckRequested: view.volumeAction("check", view.volume)
                onRepairRequested: view.volumeAction("repair", view.volume)
                onDeleteRequested: view.volumeAction("delete", view.volume)
                onCreateRequested: view.volumeAction("create", view.volume)
            }
        }
    }
}
