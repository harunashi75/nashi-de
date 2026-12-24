pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Créer une partition dans un espace libre
NDialog {
    id: dialog

    required property var client
    required property var filesystems

    property real offset: 0
    property real available: 0

    readonly property real mebi: 1024 * 1024
    // Début aligné sur 1 Mio, comme le font les outils de partitionnement
    readonly property real alignedOffset: Math.ceil(offset / mebi) * mebi
    readonly property real maxMebi: Math.max(1, Math.floor((offset + available - alignedOffset) / mebi))

    signal submitted(real offset, real size, string filesystem, string label)

    function ask(freeOffset, freeSize) {
        offset = freeOffset
        available = freeSize
        slider.value = maxMebi
        nameField.text = ""
        fsBox.currentIndex = 0
        open()
    }

    title: qsTr("Créer une partition")
    anchors.centerIn: Overlay.overlay
    width: Math.min(460, (parent?.width ?? 460) - 40)
    modal: true
    standardButtons: Dialog.Ok | Dialog.Cancel
    onAccepted: submitted(alignedOffset, Math.round(slider.value) * mebi, fsBox.currentValue, nameField.text)

    contentItem: ColumnLayout {
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            Text { text: qsTr("Taille"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
            Item { Layout.fillWidth: true }
            Text {
                text: qsTr("%1 sur %2").arg(dialog.client.formatSize(Math.round(slider.value) * dialog.mebi))
                    .arg(dialog.client.formatSize(dialog.maxMebi * dialog.mebi))
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
        }
        NSlider {
            id: slider

            Layout.fillWidth: true
            from: 1
            to: dialog.maxMebi
            stepSize: 1
            Accessible.name: qsTr("Taille de la partition")
        }

        Text { text: qsTr("Système de fichiers"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NComboBox {
            id: fsBox

            Layout.fillWidth: true
            model: dialog.filesystems
            textRole: "text"
            valueRole: "value"
            Accessible.name: qsTr("Système de fichiers")
        }

        Text { text: qsTr("Nom"); color: Theme.mutedTextColor; font.pixelSize: Theme.fontSmall }
        NTextField {
            id: nameField

            Layout.fillWidth: true
            inCard: true
            maximumLength: 32
            placeholderText: qsTr("Sans nom")
            Accessible.name: qsTr("Nom de la partition")
        }
    }
}
