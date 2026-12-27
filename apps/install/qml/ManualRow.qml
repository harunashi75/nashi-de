pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Une partition ou un espace libre du plan manuel. Choisie, la rangée
// s'ouvre sur ses mots : à quoi elle sert, la formater, la supprimer.
ColumnLayout {
    id: row

    required property var modelData
    required property int index
    required property InstallChoices choices

    readonly property bool free: modelData.kind === "free"
    readonly property bool open: choices.openRow === index
    readonly property string use: modelData.use ?? ""

    function useLabel(use) {
        return use === "/" ? qsTr("/ système") : use === "/home" ? qsTr("/home fichiers")
            : use === "efi" ? qsTr("EFI démarrage") : qsTr("rien")
    }

    spacing: 0

    Item {
        Layout.fillWidth: true
        implicitHeight: 36

        RowLayout {
            anchors.fill: parent
            spacing: 10

            Rectangle {
                implicitWidth: 5
                implicitHeight: 5
                radius: 2.5
                color: row.use !== "" ? Theme.accentTextColor : "transparent"
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: row.free ? qsTr("espace libre")
                    : row.modelData.isNew ? qsTr("nouvelle partition")
                    : [row.choices.partitionName(row.modelData), row.modelData.label || (row.modelData.esp ? "EFI" : "")]
                        .filter(word => word !== "").join(" · ")
                color: row.open || press.lit ? Theme.textColor : Theme.mutedTextColor
                font.pixelSize: Theme.scaled(14)
                elide: Text.ElideRight
            }
            Text {
                Layout.preferredWidth: 80
                textFormat: Text.PlainText
                text: row.free ? "" : row.modelData.format ? (row.use === "efi" ? "vfat" : "ext4") : row.modelData.fstype
                color: Theme.subtleTextColor
                font.pixelSize: Theme.scaled(13)
                elide: Text.ElideRight
            }
            Text {
                Layout.preferredWidth: 80
                horizontalAlignment: Text.AlignRight
                text: Installer.sizeLabel(row.modelData.size)
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(14)
            }
            Text {
                Layout.preferredWidth: 90
                horizontalAlignment: Text.AlignRight
                text: row.use === "efi" ? "EFI" : row.use !== "" ? row.use
                    : row.modelData.format && !row.modelData.isNew ? qsTr("formatée") : ""
                color: row.use !== "" ? Theme.accentTextColor : Theme.dangerColor
                font.pixelSize: Theme.scaled(13)
            }
        }

        NPress {
            id: press
            reach: 0
            name: (row.free ? qsTr("espace libre") : row.modelData.isNew ? qsTr("nouvelle partition")
                : row.choices.partitionTitle(row.modelData)) + " " + Installer.sizeLabel(row.modelData.size)
            onClicked: row.choices.openRow = row.open ? -1 : row.index
        }
    }

    // Un espace libre : la taille, puis créer
    RowLayout {
        id: creation

        // Sans partition EFI, c'est elle qu'on crée d'abord
        readonly property bool needsEfi: !row.choices.manual.some(entry => entry.esp || entry.use === "efi")
            && row.modelData.size > 2e9
        readonly property string proposal: needsEfi ? "1" : String(Math.floor(row.modelData.size / 1e8) / 10)
            .replace(".", Qt.locale().decimalPoint)

        function create() {
            // Taille laissée telle quelle : tout l'espace
            const bytes = !needsEfi && size.text === proposal ? row.modelData.size
                : Number(size.text.replace(",", ".")) * 1e9
            if (bytes > 0)
                row.choices.createPartition(row.index, bytes)
        }

        Layout.alignment: Qt.AlignHCenter
        Layout.fillWidth: false
        Layout.bottomMargin: 8
        visible: row.open && row.free
        spacing: 10

        Text {
            text: qsTr("taille, en Go")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
        NTextField {
            id: size
            Layout.preferredWidth: 80
            horizontalAlignment: TextInput.AlignHCenter
            text: creation.proposal
            inputMethodHints: Qt.ImhFormattedNumbersOnly
            validator: RegularExpressionValidator { regularExpression: /[0-9]{1,6}([.,][0-9]{0,2})?/ }
            Accessible.name: qsTr("Taille de la partition, en gigaoctets")
            onAccepted: creation.create()
        }
        NButton {
            primary: true
            text: qsTr("crée la partition")
            onClicked: creation.create()
        }
    }

    Flow {
        Layout.alignment: Qt.AlignHCenter
        Layout.maximumWidth: row.width
        Layout.bottomMargin: 8
        visible: row.open && !row.free
        spacing: 18

        Repeater {
            model: row.free ? [] : Installer.manualUses(row.modelData)

            delegate: PlaceChoice {
                required property string modelData

                chosen: row.use === modelData
                title: row.useLabel(modelData)
                onPicked: row.choices.usePartition(row.index, modelData)
            }
        }
        Row {
            // / et les nouvelles sont toujours formatées, une EFI gardée jamais
            readonly property bool settled: row.modelData.isNew || row.modelData.esp || row.use === "/"
                || (row.use === "/home" && !row.modelData.homeUsable)

            visible: !settled
            spacing: 6

            Text {
                height: 28
                verticalAlignment: Text.AlignVCenter
                text: qsTr("formater en ext4")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(14)
            }
            NSwitch {
                implicitHeight: 28
                checked: row.modelData.format ?? false
                Accessible.name: qsTr("Formater en ext4")
                onToggled: value => row.choices.formatPartition(row.index, value)
            }
        }
        Text {
            height: 28
            verticalAlignment: Text.AlignVCenter
            text: qsTr("supprime")
            color: remove.lit ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)

            NPress {
                id: remove
                ink: Theme.dangerColor
                onClicked: row.choices.deletePartition(row.index)
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: Theme.lineColor
    }
}
