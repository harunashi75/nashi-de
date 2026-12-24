pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Plus de choix : /home gardé, version légère
ColumnLayout {
    id: page

    required property InstallChoices choices

    spacing: 4

    Text {
        Layout.alignment: Qt.AlignHCenter
        text: qsTr("tes fichiers (/home)")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }
    PlaceChoice {
        chosen: !page.choices.selectedHome
        title: qsTr("avec le système")
        note: qsTr("nouveaux")
        onPicked: page.choices.homePartition = ""
    }
    Repeater {
        model: page.choices.homeChoices

        delegate: PlaceChoice {
            required property var modelData

            chosen: page.choices.homePartition === modelData.path
            title: qsTr("garder %1").arg(page.choices.partitionName(modelData))
            note: qsTr("%1 · rien n’y est effacé").arg(page.choices.partitionLabel(modelData))
            onPicked: page.choices.homePartition = modelData.path
        }
    }
    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.maximumWidth: 460
        visible: !!page.choices.selectedHome
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: page.choices.encrypt
            ? qsTr("Ton dossier y est repris s’il porte le même nom de compte. Ce /home-là n’est pas chiffré.")
            : qsTr("Ton dossier y est repris s’il porte le même nom de compte.")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    // Légère : sans les morceaux de Plasma que Nashi peut remplacer
    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 18
        spacing: 14

        Text {
            text: qsTr("version légère")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)
        }
        NSwitch {
            checked: page.choices.light
            Accessible.name: qsTr("Version légère, sans Plasma")
            onToggled: value => page.choices.light = value
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        Layout.maximumWidth: 460
        visible: page.choices.light
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: qsTr("Sans Plasma : je gère moi-même l’écran et la veille. Le partage d’écran (appels, OBS) n’y est pas.")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    NButton {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 14
        primary: true
        text: qsTr("c’est bon")
        onClicked: page.choices.moreChoices = false
    }

    Item { Layout.fillHeight: true }
}
