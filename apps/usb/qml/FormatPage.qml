pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit

// Formater la clé : une seule partition, prête à l'emploi
ColumnLayout {
    id: page

    required property var client
    required property var session
    property string target: ""

    readonly property string filesystem: fsBox.currentValue ?? ""
    readonly property string table: tableChoice.current
    readonly property string label: nameField.text
    readonly property bool ready: target !== "" && filesystem !== "" && !session.running

    signal targetPicked(string path)
    signal formatRequested()

    readonly property var filesystems: [
        { value: "vfat", text: qsTr("FAT32 (tous les appareils, fichiers jusqu'à 4 Go)") },
        { value: "exfat", text: qsTr("exFAT (tous systèmes, gros fichiers)") },
        { value: "ntfs", text: qsTr("NTFS (Windows)") },
        { value: "ext4", text: qsTr("ext4 (Linux)") }
    ].filter(item => client.canFormat(item.value))

    spacing: 12

    NCard {
        Layout.fillWidth: true

        Text {
            text: qsTr("Clé USB")
            color: Theme.mutedTextColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        TargetPicker {
            Layout.fillWidth: true
            client: page.client
            session: page.session
            chosen: page.target
            locked: page.session.running
            onPicked: path => page.targetPicked(path)
        }
    }

    NCard {
        Layout.fillWidth: true

        Text { text: qsTr("Système de fichiers"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NComboBox {
            id: fsBox

            Layout.fillWidth: true
            enabled: !page.session.running
            model: page.filesystems
            textRole: "text"
            valueRole: "value"
            Accessible.name: qsTr("Système de fichiers")
        }

        Text { text: qsTr("Nom de la clé"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NTextField {
            id: nameField

            Layout.fillWidth: true
            inCard: true
            enabled: !page.session.running
            maximumLength: fsBox.currentValue === "vfat" ? 11 : 32
            placeholderText: qsTr("Sans nom")
            Accessible.name: qsTr("Nom de la clé")
        }

        Text { text: qsTr("Table de partitions"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NSegmented {
            id: tableChoice

            Layout.fillWidth: true
            enabled: !page.session.running
            current: "dos"
            options: [
                { value: "dos", text: qsTr("MBR (le plus compatible)") },
                { value: "gpt", text: qsTr("GPT") }
            ]
            onActivated: value => current = value
        }
    }

    NButton {
        Layout.alignment: Qt.AlignRight
        primary: true
        enabled: page.ready
        text: qsTr("Formater la clé…")
        onClicked: page.formatRequested()
    }
}
