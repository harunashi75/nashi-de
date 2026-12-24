pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Le disque, puis où sur ce disque, et le chiffrement : des mots, la lumière
// devant le choisi
ColumnLayout {
    id: page

    required property InstallChoices choices

    spacing: 4

    Repeater {
        model: Installer.disks

        delegate: Item {
            id: diskRow

            required property var modelData
            readonly property bool selected: modelData.path === page.choices.disk
            readonly property bool lit: selected || diskHover.hovered || activeFocus

            Layout.alignment: Qt.AlignHCenter
            implicitWidth: diskLine.implicitWidth
            implicitHeight: 34
            activeFocusOnTab: modelData.usable

            Accessible.role: Accessible.RadioButton
            Accessible.name: page.choices.diskLabel(modelData)
            Accessible.checkable: true
            Accessible.checked: selected

            Keys.onSpacePressed: page.choices.chooseDisk(modelData)
            Keys.onReturnPressed: page.choices.chooseDisk(modelData)

            Row {
                id: diskLine

                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 5
                    height: 5
                    radius: 2.5
                    color: diskRow.selected ? Theme.accentTextColor : "transparent"
                }
                Text {
                    id: diskName

                    textFormat: Text.PlainText
                    text: diskRow.modelData.model !== "" ? diskRow.modelData.model : diskRow.modelData.path
                    color: !diskRow.modelData.usable ? Theme.subtleTextColor
                        : diskRow.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(16)
                    font.underline: diskRow.activeFocus
                }
                Text {
                    anchors.baseline: diskName.baseline
                    textFormat: Text.PlainText
                    text: {
                        const entry = diskRow.modelData
                        const parts = [entry.sizeLabel]
                        if (entry.transport !== "")
                            parts.push(entry.transport.toUpperCase())
                        if (entry.live)
                            parts.push(qsTr("clé Nashi OS"))
                        else if (entry.inUse)
                            parts.push(qsTr("en cours d’utilisation"))
                        else if (entry.tooSmall)
                            parts.push(qsTr("trop petit (20 Go au moins)"))
                        else if (entry.removable)
                            parts.push(qsTr("amovible"))
                        return parts.join(" · ")
                    }
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.scaled(13)
                }
            }

            HoverHandler {
                id: diskHover
                enabled: diskRow.modelData.usable
                cursorShape: Qt.PointingHandCursor
            }
            TapHandler {
                enabled: diskRow.modelData.usable
                onTapped: page.choices.chooseDisk(diskRow.modelData)
            }
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 18
        visible: !!page.choices.selectedDisk && page.choices.selectedDisk.usable
        text: qsTr("et sur ce disque ?")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    PlaceChoice {
        visible: !!page.choices.selectedDisk && page.choices.selectedDisk.usable && page.choices.selectedDisk.gpt
        available: !!page.choices.selectedDisk && page.choices.selectedDisk.freeUsable
        chosen: page.choices.mode === "free"
        title: qsTr("dans l’espace libre")
        note: !page.choices.selectedDisk ? ""
            : page.choices.selectedDisk.freeUsable
                ? qsTr("%1 · rien n’est effacé").arg(page.choices.selectedDisk.freeLabel)
                : qsTr("%1 · pas assez (21 Go au moins)").arg(page.choices.selectedDisk.freeLabel)
        onPicked: {
            page.choices.mode = "free"
            page.choices.partition = ""
        }
    }

    Repeater {
        model: page.choices.selectedDisk && page.choices.selectedDisk.usable && page.choices.selectedDisk.gpt
            ? page.choices.selectedDisk.partitions : []

        delegate: PlaceChoice {
            required property var modelData

            visible: modelData.usable || modelData.size >= 1000000000
            available: modelData.usable
            chosen: page.choices.mode === "partition" && page.choices.partition === modelData.path
            title: qsTr("à la place de %1").arg(page.choices.partitionName(modelData))
            note: modelData.usable ? qsTr("%1 · effacée").arg(page.choices.partitionLabel(modelData))
                                   : qsTr("%1 · trop petite").arg(page.choices.partitionLabel(modelData))
            onPicked: {
                page.choices.mode = "partition"
                page.choices.partition = modelData.path
            }
        }
    }

    PlaceChoice {
        visible: !!page.choices.selectedDisk && page.choices.selectedDisk.usable
        chosen: page.choices.mode === "disk"
        title: qsTr("tout le disque")
        note: qsTr("tout est effacé")
        onPicked: {
            page.choices.mode = "disk"
            page.choices.partition = ""
        }
    }

    // Chiffrer : une phrase secrète, demandée à chaque démarrage
    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 16
        visible: !!page.choices.selectedDisk && page.choices.selectedDisk.usable
        spacing: 14

        Text {
            text: qsTr("chiffrer le système")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(14)
        }
        NSwitch {
            checked: page.choices.encrypt
            Accessible.name: qsTr("Chiffrer le système")
            onToggled: value => page.choices.encrypt = value
        }
    }

    GridLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        visible: page.choices.encrypt && !!page.choices.selectedDisk && page.choices.selectedDisk.usable
        columns: 2
        columnSpacing: 22
        rowSpacing: 4

        Text {
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            text: qsTr("phrase secrète")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
        NTextField {
            Layout.preferredWidth: 280
            echoMode: TextInput.Password
            text: page.choices.passphrase
            Accessible.name: qsTr("Phrase secrète du chiffrement")
            onTextEdited: page.choices.passphrase = text
            onActiveFocusChanged: page.choices.secretTyping = activeFocus
        }
        Text {
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            text: qsTr("encore")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
        NTextField {
            Layout.preferredWidth: 280
            echoMode: TextInput.Password
            text: page.choices.passphraseConfirmation
            Accessible.name: qsTr("Confirmer la phrase secrète")
            onTextEdited: page.choices.passphraseConfirmation = text
            onActiveFocusChanged: page.choices.secretTyping = activeFocus
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        Layout.maximumWidth: 460
        visible: page.choices.encrypt && !!page.choices.selectedDisk && page.choices.selectedDisk.usable
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: page.choices.passphraseConfirmation !== "" && page.choices.passphrase !== page.choices.passphraseConfirmation
            ? qsTr("Les deux phrases sont différentes.")
            : page.choices.passphrase !== "" && page.choices.passphrase.length < 8
                ? qsTr("Courte : 8 caractères ou plus la rendent difficile à deviner.")
                : qsTr("Demandée à chaque démarrage, avant tout le reste. Perdue, tes fichiers le sont aussi : je ne peux pas la retrouver.")
        color: page.choices.passphraseConfirmation !== "" && page.choices.passphrase !== page.choices.passphraseConfirmation
            ? Theme.dangerColor : Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    // Le reste, à part : /home gardé, version légère
    NButton {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 10
        visible: !!page.choices.selectedDisk && page.choices.selectedDisk.usable
        text: page.choices.selectedHome || page.choices.light
            ? qsTr("plus de choix · %1").arg(page.choices.choicesSummary())
            : qsTr("plus de choix…")
        onClicked: page.choices.moreChoices = true
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 4
        visible: !!page.choices.selectedDisk && page.choices.selectedDisk.usable && !page.choices.selectedDisk.gpt
        text: qsTr("Table de partitions ancienne (MBR) : seulement tout le disque.")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        visible: Installer.disks.length === 0
        text: qsTr("Aucun disque trouvé.")
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled(14)
    }

    NButton {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 10
        text: qsTr("actualise")
        onClicked: Installer.refreshDisks()
    }

    Item { Layout.fillHeight: true }
}
