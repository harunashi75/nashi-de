pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// « partitions… » d'un disque ou d'une clé : ce qu'était l'app Disques, pour
// un seul disque, dans Lieux. Volumes, formater, partitionner, renommer,
// vérifier et réparer, par UDisks.
Item {
    id: sheet

    required property var client
    property string drivePath: ""

    readonly property var drive: client.drive(drivePath)
    readonly property bool hasDrive: drive.path !== undefined

    // Systèmes de fichiers proposés, selon ce qu'UDisks sait créer ici
    readonly property var filesystems: {
        const all = [
            { value: "ext4", text: qsTr("ext4 (Linux)") },
            { value: "vfat", text: qsTr("FAT32 (clés, cartes, tous systèmes)") },
            { value: "exfat", text: qsTr("exFAT (gros fichiers, tous systèmes)") },
            { value: "ntfs", text: qsTr("NTFS (Windows)") },
            { value: "btrfs", text: qsTr("Btrfs") },
            { value: "xfs", text: qsTr("XFS") },
            { value: "f2fs", text: qsTr("F2FS") },
            { value: "swap", text: qsTr("Espace d’échange (swap)") }
        ]
        const known = client.supportedFilesystems
        const offered = all.filter(item => known.indexOf(item.value) >= 0)
        offered.push({ value: "empty", text: qsTr("Aucun (non formaté)") })
        return offered
    }

    function handleVolume(action, volume) {
        const path = volume.path
        switch (action) {
        case "mount":
            client.mount(path)
            break
        case "unmount":
            client.unmount(path)
            break
        case "open":
            Qt.openUrlExternally("file://" + encodeURI(volume.mountPoint))
            break
        case "check":
            client.check(path)
            break
        case "repair":
            confirm.ask(qsTr("Réparer %1").arg(volume.device),
                qsTr("Le volume sera démonté, puis réparé. Une réparation peut supprimer des fichiers corrompus."),
                [])
            confirm.pending = () => client.repair(path)
            break
        case "rename":
            rename.ask(qsTr("Renommer le volume"), qsTr("Nouveau nom de %1").arg(volume.device), volume.label,
                volume.fsType === "vfat" ? 11 : volume.fsType === "ntfs" ? 32 : 16)
            rename.target = path
            break
        case "format":
            format.target = path
            format.ask(volume.device, volume.label)
            break
        case "delete":
            confirm.ask(qsTr("Supprimer %1").arg(volume.device),
                qsTr("La partition (%1) sera supprimée avec toutes ses données. Cette action est irréversible.")
                    .arg(client.formatSize(volume.size)), [])
            confirm.pending = () => client.deletePartition(path)
            break
        case "create":
            partition.ask(volume.offset, volume.size)
            break
        }
    }

    function handleDrive(action) {
        const path = drive.path
        if (action === "eject") {
            client.eject(path)
        } else if (action === "powerOff") {
            client.powerOff(path)
        } else if (action === "createTable") {
            confirm.ask(qsTr("Effacer %1").arg(drive.name),
                qsTr("Toutes les partitions et leurs données (%1) seront effacées. Cette action est irréversible.")
                    .arg(client.formatSize(drive.size)),
                [{ value: "gpt", text: qsTr("GPT (recommandé)") }, { value: "dos", text: qsTr("MBR (anciens PC)") }])
            confirm.pending = choice => client.createTable(path, choice)
        }
    }

    ConfirmDialog {
        id: confirm

        property var pending: null

        onConfirmed: choice => {
            if (pending)
                pending(choice)
            pending = null
        }
    }

    TextDialog {
        id: rename

        property string target: ""

        onSubmitted: text => sheet.client.setLabel(target, text)
    }

    FormatDialog {
        id: format

        property string target: ""

        filesystems: sheet.filesystems
        onSubmitted: (filesystem, label, erase) => sheet.client.format(target, filesystem, label, erase)
    }

    PartitionDialog {
        id: partition

        client: sheet.client
        filesystems: sheet.filesystems
        onSubmitted: (offset, size, filesystem, label) =>
            sheet.client.createPartition(sheet.drive.blockPath, offset, size, filesystem, label)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        // Opération en cours : quelques mots et un trait qui avance
        Column {
            Layout.fillWidth: true
            visible: sheet.client.busy
            spacing: 6

            Text {
                width: parent.width
                text: sheet.client.busyText
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall + 1
                elide: Text.ElideRight
            }
            Item {
                width: parent.width
                height: 1
                clip: true

                Rectangle {
                    anchors.fill: parent
                    color: Theme.lineColor
                }
                Rectangle {
                    id: slider

                    width: parent.width * 0.3
                    height: 1
                    color: Theme.accentColor

                    SequentialAnimation on x {
                        running: sheet.client.busy && !Theme.reduceMotion
                        loops: Animation.Infinite
                        NumberAnimation { from: 0; to: slider.parent.width * 0.7; duration: 900; easing.type: Easing.InOutQuad }
                        NumberAnimation { from: slider.parent.width * 0.7; to: 0; duration: 900; easing.type: Easing.InOutQuad }
                    }
                }
            }
        }

        Loader {
            Layout.fillWidth: true
            Layout.fillHeight: true
            active: sheet.hasDrive
            visible: active

            sourceComponent: DriveView {
                client: sheet.client
                drive: sheet.drive
                onVolumeAction: (action, volume) => sheet.handleVolume(action, volume)
                onDriveAction: action => sheet.handleDrive(action)
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !sheet.hasDrive
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: qsTr("Ce disque n’est plus là.")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontBody
        }
    }
}
