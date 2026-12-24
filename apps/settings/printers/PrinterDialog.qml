import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Gérer une imprimante : par défaut, pause, page de test, suppression
NDialog {
    id: dialog

    property string name: ""
    readonly property var printer: PrinterSettings.printers.find(entry => entry.id === name) ?? ({})
    property bool confirmRemove: false

    function edit(id) {
        name = id
        confirmRemove = false
        open()
    }

    title: printer.label ?? name
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, parent ? parent.width - 40 : 480)

    // Imprimante supprimée pendant que le dialogue était ouvert
    onPrinterChanged: if (opened && printer.id === undefined) close()

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: [dialog.printer.makeModel ?? "", dialog.printer.uri ?? ""].filter(part => part !== "").join("\n")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WrapAnywhere
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.confirmRemove

            Text {
                Layout.fillWidth: true
                text: qsTr("Imprimante par défaut")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
            NSwitch {
                Accessible.name: qsTr("Imprimante par défaut")
                enabled: !PrinterSettings.busy && dialog.printer.isDefault !== true
                checked: dialog.printer.isDefault === true
                onToggled: value => { if (value) PrinterSettings.setDefault(dialog.name) }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.confirmRemove

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: qsTr("En pause")
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(13)
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Les documents attendent dans la file jusqu’à la reprise.")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(13)
                    wrapMode: Text.WordWrap
                }
            }
            NSwitch {
                Accessible.name: qsTr("En pause")
                enabled: !PrinterSettings.busy
                checked: dialog.printer.paused === true
                onToggled: value => PrinterSettings.setPaused(dialog.name, value)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.confirmRemove

            Text {
                Layout.fillWidth: true
                text: qsTr("Page de test")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
            NButton {
                text: qsTr("Imprimer")
                enabled: !PrinterSettings.busy && dialog.printer.paused !== true
                onClicked: PrinterSettings.printTestPage(dialog.name)
            }
        }

        Text {
            Layout.fillWidth: true
            visible: dialog.confirmRemove
            text: qsTr("Supprimer « %1 » ? Les documents en attente pour elle seront annulés.").arg(dialog.printer.label ?? dialog.name)
            color: Theme.textColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
        }
    }

    footer: Item {
        implicitHeight: 58

        NButton {
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.top: parent.top
            visible: !dialog.confirmRemove
            text: qsTr("Supprimer…")
            onClicked: dialog.confirmRemove = true
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: parent.top
            spacing: 8

            NButton {
                visible: dialog.confirmRemove
                text: qsTr("Annuler")
                onClicked: dialog.confirmRemove = false
            }
            NButton {
                visible: dialog.confirmRemove
                primary: true
                text: qsTr("Supprimer")
                enabled: !PrinterSettings.busy
                onClicked: {
                    PrinterSettings.remove(dialog.name)
                    dialog.close()
                }
            }
            NButton {
                visible: !dialog.confirmRemove
                text: qsTr("Fermer")
                onClicked: dialog.close()
            }
        }
    }
}
