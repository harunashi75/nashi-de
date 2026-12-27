pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Le partitionnement manuel : le plan se change ici, rangée par rangée ;
// le disque n'est touché qu'à l'installation
PageScroll {
    id: page

    required property InstallChoices choices

    component Note: Text {
        Layout.fillWidth: true
        Layout.topMargin: 8
        visible: text !== ""
        horizontalAlignment: Text.AlignHCenter
        textFormat: Text.PlainText
        wrapMode: Text.WordWrap
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    DiskDrawing {
        Layout.fillWidth: true
        choices: page.choices
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 14
        spacing: 0

        Repeater {
            model: page.choices.manual

            delegate: ManualRow {
                Layout.fillWidth: true
                choices: page.choices
            }
        }
    }

    // Un /home d'un autre disque, gardé tel quel
    Note {
        Layout.topMargin: 14
        visible: page.choices.homeChoices.length > 0
        text: qsTr("sur tes autres disques")
    }
    Repeater {
        model: page.choices.homeChoices

        delegate: PlaceChoice {
            required property var modelData

            chosen: page.choices.homePartition === modelData.path
            title: qsTr("garder %1 comme /home").arg(page.choices.partitionName(modelData))
            note: page.choices.partitionLabel(modelData)
            onPicked: page.choices.keepHome(chosen ? "" : modelData.path)
        }
    }

    Note {
        text: page.choices.manualProblem
    }
    Note {
        visible: page.choices.manualProblem === "" && page.choices.manual.some(entry => entry.use === "efi" && !entry.isNew)
        text: qsTr("Je garde cette partition EFI telle quelle, et je prends 1 Go de « / » pour mon démarrage.")
    }
    Note {
        text: page.choices.lossText()
        color: Theme.dangerColor
    }
    Note {
        visible: page.choices.keptHomeUsed
        text: page.choices.encrypt
            ? qsTr("Ton dossier est repris s’il porte le même nom de compte. Ce /home n’est pas chiffré.")
            : qsTr("Ton dossier est repris s’il porte le même nom de compte.")
    }

    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.fillWidth: false
        Layout.topMargin: 6
        spacing: 14

        NButton {
            text: qsTr("annule mes changements")
            onClicked: page.choices.startManual()
        }
        NButton {
            text: qsTr("choix simples")
            onClicked: page.choices.chooseDisk(page.choices.selectedDisk)
        }
    }

    EncryptChoice {
        Layout.alignment: Qt.AlignHCenter
        choices: page.choices
    }
}
