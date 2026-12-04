pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiPdf

NDialog {
    id: dialog

    required property url file
    required property bool locked

    readonly property string range: rangeField.text.replace(/\s/g, "")
    readonly property bool ready: !locked && printer.printers.length > 0 && printer.validRange(range)

    signal reported(bool success, string message)

    title: "Imprimer"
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
            text: dialog.locked ? "Les documents protégés par mot de passe ne peuvent pas être imprimés."
                : "Aucune imprimante. Ajoutez-en une dans Réglages → Imprimantes."
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
        }

        Text {
            text: "Imprimante"
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        NComboBox {
            id: printerBox

            Layout.fillWidth: true
            model: printer.printers
            Accessible.name: "Imprimante"
        }

        Text {
            text: "Copies"
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        NTextField {
            id: copiesField

            Layout.preferredWidth: 90
            validator: IntValidator { bottom: 1; top: 99 }
            Accessible.name: "Nombre de copies"
        }

        Text {
            text: "Pages (vide : toutes)"
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        NTextField {
            id: rangeField

            Layout.fillWidth: true
            placeholderText: "1-3,5"
            Accessible.name: "Pages à imprimer"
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
                text: "Annuler"
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: "Imprimer"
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
