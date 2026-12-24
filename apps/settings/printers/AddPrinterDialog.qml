pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Ajouter une imprimante : appareils trouvés par CUPS, ou adresse saisie ;
// file sans pilote (IPP Everywhere, AirPrint)
NDialog {
    id: dialog

    // Appareil choisi dans la liste ; vide si l'adresse est saisie
    property string chosenUri: ""
    readonly property string uri: chosenUri !== "" ? chosenUri : PrinterSettings.normalizeUri(address.text)
    readonly property string nameProblem: PrinterSettings.checkName(queueName.text)
    readonly property bool valid: uri !== "" && nameProblem === ""

    function start() {
        chosenUri = ""
        address.text = ""
        queueName.text = ""
        info.text = ""
        location.text = ""
        open()
        PrinterSettings.discover()
    }

    function choose(device) {
        chosenUri = device.uri
        address.text = ""
        queueName.text = device.name
        info.text = device.label
    }

    title: qsTr("Ajouter une imprimante")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(540, parent ? parent.width - 40 : 540)

    Connections {
        target: PrinterSettings
        function onDone(action) {
            if (action === "add")
                dialog.close()
        }
    }

    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                text: PrinterSettings.discovering ? qsTr("Recherche des imprimantes…") : qsTr("Imprimantes trouvées")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(13)
                font.weight: Font.DemiBold
            }
            NButton {
                text: qsTr("Chercher de nouveau")
                enabled: !PrinterSettings.discovering
                onClicked: PrinterSettings.discover()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 180
            radius: Theme.radiusMedium
            color: Theme.surfaceColor

            Text {
                anchors.centerIn: parent
                width: parent.width - 40
                visible: !PrinterSettings.discovering && PrinterSettings.devices.length === 0
                text: qsTr("Aucune imprimante trouvée. Vérifiez qu’elle est allumée, ou saisissez son adresse.")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(13)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            ListView {
                id: devices

                anchors.fill: parent
                anchors.margins: 6
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: PrinterSettings.devices
                ScrollBar.vertical: NScrollBar {}

                delegate: ItemDelegate {
                    id: row

                    required property var modelData
                    readonly property bool selected: modelData.uri === dialog.chosenUri

                    width: devices.width
                    padding: 8
                    enabled: !modelData.added
                    Accessible.name: modelData.label
                    onClicked: dialog.choose(modelData)

                    contentItem: ColumnLayout {
                        spacing: 1

                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: row.modelData.label + (row.modelData.added ? qsTr(" · déjà ajoutée") : "")
                            elide: Text.ElideRight
                            color: row.selected ? Theme.inkColor : Theme.textColor
                            opacity: row.modelData.added ? 0.6 : 1
                            font.pixelSize: Theme.scaled(13)
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: (row.modelData.network ? qsTr("Réseau · ") : qsTr("USB · ")) + row.modelData.uri
                            elide: Text.ElideMiddle
                            color: row.selected ? Theme.inkColor : Theme.mutedTextColor
                            font.pixelSize: Theme.scaled(12)
                        }
                    }

                    background: Rectangle {
                        radius: Theme.radiusMenuItem
                        color: row.selected ? Theme.accentColor
                            : row.hovered ? Theme.surfaceHoverColor : "transparent"
                    }
                }
            }
        }

        NTextField {
            id: address

            Layout.fillWidth: true
            inCard: true
            placeholderText: qsTr("Ou son adresse : 192.168.1.20, ipp://imprimante.local/ipp/print")
            Accessible.name: qsTr("Adresse de l’imprimante")
            onTextEdited: {
                dialog.chosenUri = ""
                if (queueName.text === "" || queueName.text.startsWith(qsTr("Imprimante")))
                    queueName.text = PrinterSettings.suggestName(qsTr("Imprimante"))
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            columns: 2
            columnSpacing: 8
            rowSpacing: 8

            NTextField {
                id: info

                Layout.fillWidth: true
                Layout.columnSpan: 2
                inCard: true
                placeholderText: qsTr("Nom affiché (Imprimante du salon…)")
                Accessible.name: qsTr("Nom affiché")
            }
            NTextField {
                id: queueName

                Layout.fillWidth: true
                inCard: true
                placeholderText: qsTr("Nom de la file")
                Accessible.name: qsTr("Nom de la file d’impression")
            }
            NTextField {
                id: location

                Layout.fillWidth: true
                inCard: true
                placeholderText: qsTr("Emplacement (facultatif)")
                Accessible.name: qsTr("Emplacement")
            }
        }

        Text {
            Layout.fillWidth: true
            text: queueName.text !== "" && dialog.nameProblem !== "" ? dialog.nameProblem
                : qsTr("Sans pilote : convient aux imprimantes compatibles IPP Everywhere ou AirPrint, soit la plupart des modèles récents.")
            color: queueName.text !== "" && dialog.nameProblem !== "" ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
        }
    }

    footer: Item {
        implicitHeight: 58

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: parent.top
            spacing: 8

            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: PrinterSettings.busy ? qsTr("Ajout…") : qsTr("Ajouter")
                enabled: dialog.valid && !PrinterSettings.busy
                onClicked: PrinterSettings.add(queueName.text, dialog.uri, info.text, location.text)
            }
        }
    }
}
