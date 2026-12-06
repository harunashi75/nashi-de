pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit

// Choix de la clé : seuls les supports amovibles sont proposés, jamais
// un disque du système
ColumnLayout {
    id: picker

    required property var client
    required property var session
    property string chosen: ""
    property bool locked: false

    signal picked(string path)

    readonly property var entries: session.targets.map(target => ({
        path: target.path,
        text: (target.name || qsTr("Clé USB")) + " — " + client.formatSize(target.size) + " (" + target.device + ")"
    }))

    function sync() {
        let index = entries.findIndex(entry => entry.path === chosen)
        if (index < 0 && entries.length > 0) {
            index = 0
            picked(entries[0].path)
        } else if (entries.length === 0 && chosen !== "") {
            picked("")
        }
        combo.currentIndex = index
    }

    onEntriesChanged: sync()
    Component.onCompleted: sync()

    spacing: 8

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NComboBox {
            id: combo

            Layout.fillWidth: true
            enabled: !picker.locked && picker.entries.length > 0
            model: picker.entries
            textRole: "text"
            displayText: picker.entries.length === 0 ? qsTr("Aucune clé USB branchée") : currentText
            Accessible.name: qsTr("Clé USB")
            onActivated: index => picker.picked(picker.entries[index].path)
        }
        NButton {
            text: qsTr("Actualiser")
            enabled: !picker.locked
            onClicked: picker.client.refresh()
        }
    }

    Text {
        Layout.fillWidth: true
        visible: picker.entries.length === 0
        text: qsTr("Branchez une clé USB : elle apparaît ici toute seule.")
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
        wrapMode: Text.Wrap
    }
}
