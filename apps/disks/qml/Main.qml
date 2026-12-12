pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

NWindow {
    id: window

    required property var client

    property string selected: ""
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    property string notice: ""
    property string error: ""

    readonly property var drive: client.drive(selected)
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

    function dismissMessages() {
        notice = ""
        error = ""
    }

    function selectFirst() {
        const drives = client.drives
        selected = drives.length > 0 ? drives[0].path : ""
    }

    title: qsTr("Disques")
    iconSource: "qrc:/nashi/icons/org.nashi.Disks.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-disks.svg"
    width: 980
    height: 660
    minimumWidth: 640
    minimumHeight: 440
    visible: true

    Component.onCompleted: selectFirst()

    Connections {
        target: window.client

        function onDrivesChanged() {
            if (!window.hasDrive)
                window.selectFirst()
        }
        function onFailed(message) {
            window.notice = ""
            window.error = message
        }
        function onDone(message) {
            window.error = ""
            window.notice = message
        }
    }

    Shortcut {
        sequences: [StandardKey.Refresh]
        onActivated: window.client.refresh()
    }

    function handleVolume(action, volume) {
        dismissMessages()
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
        dismissMessages()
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

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Disques")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        client: window.client
        selected: window.selected
        message: window.error || window.notice
        onSelect: path => {
            window.dismissMessages()
            window.selected = path
        }
        onVolumeAction: (action, volume) => window.handleVolume(action, volume)
        onDriveAction: action => window.handleDrive(action)
    }

    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Actualiser"); onTriggered: window.client.refresh() }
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

        onSubmitted: text => window.client.setLabel(target, text)
    }

    FormatDialog {
        id: format

        property string target: ""

        filesystems: window.filesystems
        onSubmitted: (filesystem, label, erase) => window.client.format(target, filesystem, label, erase)
    }

    PartitionDialog {
        id: partition

        client: window.client
        filesystems: window.filesystems
        onSubmitted: (offset, size, filesystem, label) =>
            window.client.createPartition(window.drive.blockPath, offset, size, filesystem, label)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 12
        visible: window.classic

        // Résultat de la dernière opération
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: message.implicitHeight + 24
            visible: window.error !== "" || window.notice !== ""
            radius: Theme.radiusControl
            color: window.error !== "" ? Theme.withAlpha(Theme.dangerColor, 0.16) : Theme.accentSoftColor

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Text {
                    id: message

                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: window.error !== "" ? window.error : window.notice
                    color: Theme.textColor
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                NButton {
                    text: qsTr("OK")
                    onClicked: window.dismissMessages()
                }
            }
        }

        // Opération en cours
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 46
            visible: window.client.busy
            radius: Theme.radiusControl
            color: Theme.veilColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: window.client.busyText
                    color: Theme.textColor
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
                Rectangle {
                    Layout.fillWidth: true
                    height: 4
                    radius: 2
                    color: Theme.surfaceHoverColor
                    clip: true

                    Rectangle {
                        id: slider

                        width: parent.width * 0.3
                        height: parent.height
                        radius: 2
                        color: Theme.accentColor

                        SequentialAnimation on x {
                            running: window.client.busy && !Theme.reduceMotion
                            loops: Animation.Infinite
                            NumberAnimation { from: 0; to: slider.parent.width * 0.7; duration: 900; easing.type: Easing.InOutQuad }
                            NumberAnimation { from: slider.parent.width * 0.7; to: 0; duration: 900; easing.type: Easing.InOutQuad }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            DriveList {
                Layout.preferredWidth: window.width < 760 ? 200 : 260
                Layout.fillHeight: true
                client: window.client
                current: window.selected
                onChosen: path => window.selected = path
            }

            Loader {
                Layout.fillWidth: true
                Layout.fillHeight: true
                active: window.hasDrive
                visible: active

                sourceComponent: DriveView {
                    client: window.client
                    drive: window.drive
                    onVolumeAction: (action, volume) => window.handleVolume(action, volume)
                    onDriveAction: action => window.handleDrive(action)
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: !window.hasDrive
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: qsTr("Choisissez un disque.")
                color: Theme.mutedTextColor
                font.pixelSize: 14
            }
        }
    }
}
