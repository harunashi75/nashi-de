import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Le disque avant, et après l'installation
GridLayout {
    id: drawing

    required property InstallChoices choices

    readonly property var disk: choices.selectedDisk
    readonly property var lostPaths: choices.losses.map(entry => entry.path)

    function sized(entry, words) {
        return [Installer.sizeLabel(entry.size)].concat(words.filter(word => word !== "")).join(" · ")
    }

    function describe(entry) {
        const row = (title, note, tone) => ({ title: title, note: note, tone: tone, size: entry.size })
        switch (entry.role) {
        case "free": return row(qsTr("libre"), sized(entry, []), "free")
        case "efi": return row("EFI", sized(entry, [entry.esp ? qsTr("gardée") : ""]), "nashi")
        case "boot": return row(qsTr("démarrage"), sized(entry, []), "nashi")
        case "system": return row("Nashi OS", sized(entry, [choices.encrypt ? qsTr("chiffré") : "ext4"]), "nashi")
        case "home": return row(qsTr("tes fichiers"), sized(entry, [entry.format ? "ext4" : qsTr("gardés")]), "nashi")
        case "data": return row(entry.path === "" ? qsTr("nouvelle") : choices.partitionTitle(entry),
                                sized(entry, [entry.path === "" ? "ext4" : qsTr("formatée")]), entry.path === "" ? "kept" : "lost")
        default: return row(choices.partitionTitle(entry), sized(entry, [qsTr("gardée")]), "kept")
        }
    }

    columns: 2
    columnSpacing: 14
    rowSpacing: 8

    component Name: Text {
        Layout.alignment: Qt.AlignTop | Qt.AlignRight
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(12)
        lineHeightMode: Text.FixedHeight
        lineHeight: 11
    }

    Name { text: qsTr("avant") }
    DiskBar {
        Layout.fillWidth: true
        parts: (drawing.disk?.layout ?? []).map(entry => entry.kind === "free"
            ? { title: qsTr("libre"), note: drawing.sized(entry, []), size: entry.size, tone: "free" }
            : { title: drawing.choices.partitionTitle(entry), note: drawing.sized(entry, [entry.fstype]), size: entry.size,
                tone: drawing.lostPaths.includes(entry.path) ? "lost" : "kept" })
    }
    Name { text: qsTr("après") }
    DiskBar {
        Layout.fillWidth: true
        parts: drawing.choices.planned.map(entry => drawing.describe(entry))
    }
}
