import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Tout ce qui a été choisi, le disque avant et après, et ce qui sera effacé
PageScroll {
    id: page

    required property InstallChoices choices

    DiskDrawing {
        Layout.fillWidth: true
        choices: page.choices
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 10
        Layout.bottomMargin: 14
        horizontalAlignment: Text.AlignHCenter
        textFormat: Text.PlainText
        text: page.choices.losses.length > 0 ? page.choices.lossText()
            : page.choices.selectedDisk?.esp ? qsTr("Rien n’est effacé. Les autres systèmes restent au menu du démarrage.")
            : qsTr("Rien n’est effacé.")
        color: page.choices.losses.length > 0 ? Theme.dangerColor : Theme.mutedTextColor
        font.pixelSize: Theme.scaled(14)
        wrapMode: Text.WordWrap
    }

    GridLayout {
        Layout.alignment: Qt.AlignHCenter
        columns: 2
        columnSpacing: 26
        rowSpacing: 4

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
        Name {
            visible: !!page.choices.selectedHome
            text: qsTr("fichiers")
        }
        Value {
            visible: !!page.choices.selectedHome
            text: qsTr("/home gardé sur %1").arg(page.choices.partitionName(page.choices.selectedHome))
        }
    }

    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.fillWidth: false
        Layout.topMargin: 10
        spacing: 14

        Text {
            text: page.choices.online ? qsTr("mettre à jour pendant l’installation")
                : qsTr("mettre à jour pendant l’installation : il faut Internet")
            color: page.choices.online ? Theme.mutedTextColor : Theme.subtleTextColor
            font.pixelSize: Theme.scaled(14)
        }
        NSwitch {
            enabled: page.choices.online
            checked: page.choices.update && page.choices.online
            Accessible.name: qsTr("Mettre à jour pendant l’installation")
            onToggled: value => page.choices.update = value
        }
    }
}
