pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: page
    property string jobToCancel: ""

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
    }

    NDialog {
        id: cancelJob
        anchors.centerIn: Overlay.overlay
        modal: true
        title: "Annuler cette tâche d’impression ?"
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: PrinterSettings.cancelJob(page.jobToCancel)
    }

    PageHeader {
        title: "Imprimantes"
        subtitle: "Imprimante par défaut, file d’impression"
    }
    ErrorBanner { id: errorBanner }

    SettingsGroup {
        SettingRow {
            title: PrinterSettings.available ? "Imprimantes configurées"
                : PrinterSettings.ready ? "Service CUPS indisponible" : "Recherche des imprimantes…"
            description: PrinterSettings.available && PrinterSettings.printers.length === 0
                ? "Aucune imprimante configurée." : ""

            NButton {
                text: "Gérer les imprimantes"
                onClicked: PrinterSettings.openManager()
            }
        }

        SettingRow {
            visible: PrinterSettings.available && PrinterSettings.printers.length > 0
            divider: true
            title: "Imprimante par défaut"

            SettingCombo {
                Accessible.name: "Imprimante par défaut"
                enabled: !PrinterSettings.busy
                model: PrinterSettings.printers
                selectedId: PrinterSettings.defaultPrinter
                placeholder: "Sélectionner une imprimante"
                onChosen: name => PrinterSettings.setDefault(name)
            }
        }

        Repeater {
            model: PrinterSettings.printers

            SettingRow {
                required property var modelData
                divider: true
                title: modelData.label
                description: modelData.status
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 17

        SectionLabel {
            Layout.fillWidth: true
            Layout.topMargin: 0
            text: "File d’impression"
        }

        NButton {
            text: "Actualiser"
            enabled: !PrinterSettings.busy
            onClicked: PrinterSettings.refresh()
        }
    }

    SettingsGroup {
        SettingRow {
            visible: PrinterSettings.jobs.length === 0
            title: PrinterSettings.available ? "Aucune tâche en attente" : "File d’impression indisponible"
        }

        Repeater {
            model: PrinterSettings.jobs

            SettingRow {
                id: job
                required property var modelData
                required property int index

                divider: index > 0
                title: modelData.id
                description: modelData.owner + " · " + modelData.time

                NButton {
                    text: "Annuler la tâche"
                    enabled: !PrinterSettings.busy
                    onClicked: {
                        page.jobToCancel = job.modelData.id
                        cancelJob.open()
                    }
                }
            }
        }
    }
}
