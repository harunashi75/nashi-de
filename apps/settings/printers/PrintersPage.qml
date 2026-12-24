pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Imprimantes : liste, imprimante par défaut, ajout et gestion, file
// d'impression ; par CUPS, sans le gestionnaire de KDE
ColumnLayout {
    id: page

    property int jobToCancel: 0

    spacing: 10
    Component.onCompleted: PrinterSettings.refresh()

    Timer {
        interval: 8000
        running: PrinterSettings.available
        repeat: true
        onTriggered: PrinterSettings.refresh()
    }

    Connections {
        target: PrinterSettings
        function onFailed(message) { errorBanner.show(message) }
        function onDone(action, message) {
            if (message !== "")
                notice.text = message
        }
    }

    NDialog {
        id: cancelJob
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Annuler cette tâche d’impression ?")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: PrinterSettings.cancelJob(page.jobToCancel)
    }

    PageHeader {
        title: qsTr("Imprimantes")
        subtitle: qsTr("Ajout, imprimante par défaut, file d’impression")
    }

    ErrorBanner { id: errorBanner }

    Text {
        id: notice

        Layout.fillWidth: true

        visible: text !== ""
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled(13)
        wrapMode: Text.WordWrap
    }

    SettingsGroup {
        SettingRow {
            visible: !PrinterSettings.available
            title: PrinterSettings.ready ? qsTr("Service d’impression indisponible") : qsTr("Recherche des imprimantes…")
            description: PrinterSettings.ready
                ? qsTr("Installez CUPS (paquet cups) et démarrez-le : systemctl enable --now cups.socket") : ""
            iconName: "printer-symbolic"
        }

        Repeater {
            model: PrinterSettings.available ? PrinterSettings.printers : []

            delegate: SettingRow {
                id: printerRow

                required property var modelData
                required property int index

                divider: index > 0
                title: modelData.label + (modelData.isDefault ? qsTr(" · par défaut") : "")
                description: [modelData.status, modelData.location].filter(part => part !== "").join(" · ")
                iconName: "printer-symbolic"

                NButton {
                    text: qsTr("Gérer")
                    onClicked: printerDialog.edit(printerRow.modelData.id)
                }
            }
        }

        SettingRow {
            visible: PrinterSettings.available
            divider: PrinterSettings.printers.length > 0
            title: PrinterSettings.printers.length > 0 ? qsTr("Ajouter une imprimante") : qsTr("Aucune imprimante")
            description: qsTr("Sur le réseau ou branchée en USB, sans pilote à installer.")
            iconName: PrinterSettings.printers.length > 0 ? "" : "printer-symbolic"

            NButton {
                text: qsTr("Ajouter…")
                enabled: !PrinterSettings.busy
                onClicked: addDialog.start()
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 17
        visible: PrinterSettings.available

        SectionLabel {
            Layout.fillWidth: true
            Layout.topMargin: 0
            text: qsTr("File d’impression")
        }

        NButton {
            text: qsTr("Actualiser")
            onClicked: PrinterSettings.refresh()
        }
    }

    SettingsGroup {
        visible: PrinterSettings.available

        SettingRow {
            visible: PrinterSettings.jobs.length === 0
            title: qsTr("Aucune tâche en attente")
        }

        Repeater {
            model: PrinterSettings.jobs

            delegate: SettingRow {
                id: job

                required property var modelData
                required property int index

                divider: index > 0
                title: modelData.title
                description: [modelData.status, modelData.printer, modelData.owner, modelData.time].join(" · ")

                NButton {
                    text: qsTr("Annuler")
                    enabled: !PrinterSettings.busy
                    onClicked: {
                        page.jobToCancel = job.modelData.id
                        cancelJob.open()
                    }
                }
            }
        }
    }

    PrinterDialog { id: printerDialog }
    AddPrinterDialog { id: addDialog }
}
