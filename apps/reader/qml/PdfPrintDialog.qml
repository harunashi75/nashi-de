pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiReader

NDialog {
    id: dialog

    required property url file
    required property bool locked

    readonly property string range: rangeField.text.replace(/\s/g, "")
    readonly property bool ready: !locked && printer.printers.length > 0 && printer.validRange(range)

    signal reported(bool success, string message)

    title: qsTr("Imprimer")
    modal: true
    focus: true
    onAboutToShow: {
        printer.refresh()
        printerBox.currentIndex = printer.printers.indexOf(printer.defaultPrinter)
        copiesField.text = "1"
        rangeField.text = ""
    }

    PdfPrinter {
        id: printer

        onFinished: (success, message) => dialog.reported(success, message)
    }

    contentItem: ColumnLayout {
        spacing: 8

        Text {
            Layout.fillWidth: true
            visible: dialog.locked || printer.printers.length === 0
            wrapMode: Text.Wrap
            text: dialog.locked ? qsTr("Les documents protégés par mot de passe ne peuvent pas être imprimés.")
                : qsTr("Aucune imprimante. Ajoutez-en une dans Réglages → Imprimantes.")
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
        }

        Text {
            text: qsTr("Imprimante")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        NComboBox {
            id: printerBox

            Layout.fillWidth: true
            model: printer.printers
            Accessible.name: qsTr("Imprimante")
        }

        Text {
            text: qsTr("Copies")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        NTextField {
            id: copiesField

            Layout.preferredWidth: 90
            validator: IntValidator { bottom: 1; top: 99 }
            Accessible.name: qsTr("Nombre de copies")
        }

        Text {
            text: qsTr("Pages (vide : toutes)")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        NTextField {
            id: rangeField

            Layout.fillWidth: true
            placeholderText: "1-3,5"
            Accessible.name: qsTr("Pages à imprimer")
        }
    }

    footer: Item {
        implicitHeight: buttons.implicitHeight + 16

        Row {
            id: buttons

            anchors.right: parent.right
            anchors.rightMargin: 20
            spacing: 8

            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: qsTr("Imprimer")
                enabled: dialog.ready
                onClicked: {
                    printer.print(printerBox.currentText, dialog.file,
                        Number(copiesField.text) || 1, dialog.range)
                    dialog.close()
                }
            }
        }
    }
}
