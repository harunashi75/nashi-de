import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Tout ce qui a été choisi, et ce qui sera effacé
ColumnLayout {
    id: page

    required property InstallChoices choices

    function plain(text) {
        return String(text ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    }

    spacing: 0

    GridLayout {
        Layout.alignment: Qt.AlignHCenter
        columns: 2
        columnSpacing: 26
        rowSpacing: 8

        component Name: Text {
            Layout.alignment: Qt.AlignRight
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(14)
        }
        component Value: Text {
            Layout.maximumWidth: 360
            textFormat: Text.PlainText
            color: Theme.textColor
            font.pixelSize: Theme.scaled(15)
            elide: Text.ElideRight
        }

        Name { text: qsTr("langue") }
        Value { text: page.choices.label(Installer.languages, Installer.language) }
        Name { text: qsTr("clavier") }
        Value {
            text: {
                const layoutName = page.choices.label(Installer.layouts, page.choices.layout)
                return page.choices.variant === "" ? layoutName
                    : qsTr("%1 · %2").arg(layoutName)
                        .arg(page.choices.label(Installer.variants(page.choices.layout), page.choices.variant))
            }
        }
        Name { text: qsTr("heure") }
        Value { text: page.choices.label(Installer.timezones, page.choices.timezone) }
        Name { text: qsTr("compte") }
        Value {
            text: page.choices.fullName !== ""
                ? qsTr("%1 (%2)").arg(page.choices.fullName).arg(page.choices.username) : page.choices.username
        }
        Name { text: qsTr("ordinateur") }
        Value { text: page.choices.hostname }
        Name { text: qsTr("disque") }
        Value { text: page.choices.diskLabel(page.choices.selectedDisk) }
        Name { text: qsTr("place") }
        Value { text: page.choices.placeLabel() }
        Name { text: qsTr("chiffrement") }
        Value { text: page.choices.encrypt ? qsTr("oui · phrase secrète au démarrage") : qsTr("non") }
        Name { text: qsTr("fichiers") }
        Value {
            text: page.choices.selectedHome
                ? qsTr("/home gardé sur %1").arg(page.choices.partitionName(page.choices.selectedHome))
                : qsTr("avec le système")
        }
        Name { text: qsTr("version") }
        Value { text: page.choices.light ? qsTr("légère · sans Plasma") : qsTr("complète") }
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 26
        horizontalAlignment: Text.AlignHCenter
        textFormat: Text.StyledText
        text: {
            const erased = "<font color='%1'>%2</font>".arg(Theme.dangerColor)
            if (page.choices.mode === "free")
                return qsTr("Rien n’est effacé : je m’installe dans l’espace libre de « %1 ». Les autres systèmes restent au menu du démarrage.")
                    .arg(page.plain(page.choices.diskLabel(page.choices.selectedDisk)))
            if (page.choices.mode === "partition")
                return qsTr("La partition %1 (%2) sera %3. Le reste du disque est gardé.")
                    .arg(page.plain(page.choices.partitionName(page.choices.selectedPartition)))
                    .arg(page.plain(page.choices.partitionLabel(page.choices.selectedPartition)))
                    .arg(erased.arg(qsTr("effacée définitivement")))
            return qsTr("Tout le contenu de « %1 » sera %2.")
                .arg(page.plain(page.choices.diskLabel(page.choices.selectedDisk)))
                .arg(erased.arg(qsTr("effacé définitivement")))
        }
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled(14)
        wrapMode: Text.WordWrap
    }

    Item { Layout.fillHeight: true }
}
