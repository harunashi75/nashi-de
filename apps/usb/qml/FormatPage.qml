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
        { value: "vfat", text: "FAT32 (tous les appareils, fichiers jusqu'à 4 Go)" },
        { value: "exfat", text: "exFAT (tous systèmes, gros fichiers)" },
        { value: "ntfs", text: "NTFS (Windows)" },
        { value: "ext4", text: "ext4 (Linux)" }
    ].filter(item => client.canFormat(item.value))

    spacing: 12

    NCard {
        Layout.fillWidth: true

        Text {
            text: "Clé USB"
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

        Text { text: "Système de fichiers"; color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NComboBox {
            id: fsBox

            Layout.fillWidth: true
            enabled: !page.session.running
            model: page.filesystems
            textRole: "text"
            valueRole: "value"
            Accessible.name: "Système de fichiers"
        }

        Text { text: "Nom de la clé"; color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NTextField {
            id: nameField

            Layout.fillWidth: true
            inCard: true
            enabled: !page.session.running
            maximumLength: fsBox.currentValue === "vfat" ? 11 : 32
            placeholderText: "Sans nom"
            Accessible.name: "Nom de la clé"
        }

        Text { text: "Table de partitions"; color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NSegmented {
            id: tableChoice

            Layout.fillWidth: true
            enabled: !page.session.running
            current: "dos"
            options: [
                { value: "dos", text: "MBR (le plus compatible)" },
                { value: "gpt", text: "GPT" }
            ]
            onActivated: value => current = value
        }
    }

    NButton {
        Layout.alignment: Qt.AlignRight
        primary: true
        enabled: page.ready
        text: "Formater la clé…"
        onClicked: page.formatRequested()
    }
}
