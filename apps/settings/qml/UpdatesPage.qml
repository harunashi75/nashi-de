pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    readonly property bool terminalUpdate: UpdateSettings.backend === "checkupdates"

    spacing: 10

    Connections {
        target: UpdateSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    NDialog {
        id: installConfirmation
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, page.width - 24)
        modal: true
        title: "Installer les mises à jour ?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: UpdateSettings.install()

        contentItem: Text {
            text: page.terminalUpdate
                ? "Le programme de mise à jour de la distribution s’ouvrira dans un terminal."
                : "PackageKit installera les mises à jour disponibles depuis les dépôts configurés."
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }

    PageHeader {
        title: "Mises à jour"
        subtitle: "Dépôts et mises à jour système"
    }
    ErrorBanner { id: errorBanner }

    SettingsGroup {
        SettingRow {
            title: UpdateSettings.installing ? "Installation en cours…"
                : UpdateSettings.busy ? "Recherche en cours…"
                : UpdateSettings.backend === "" ? "Service de mises à jour indisponible"
                : !UpdateSettings.checked ? "Mises à jour système"
                : UpdateSettings.packages.length === 0 ? "Système à jour"
                : UpdateSettings.packages.length + (UpdateSettings.packages.length === 1
                    ? " mise à jour disponible" : " mises à jour disponibles")
            description: UpdateSettings.status || (UpdateSettings.progress >= 0 && UpdateSettings.busy
                ? UpdateSettings.progress + " %" : "")

            NButton {
                text: "Rechercher"
                enabled: !UpdateSettings.busy
                onClicked: UpdateSettings.check()
            }
        }

        SettingRow {
            visible: UpdateSettings.canInstall
            divider: true
            title: "Installer les mises à jour"

            NButton {
                text: page.terminalUpdate ? "Ouvrir le programme" : "Installer"
                primary: true
                onClicked: installConfirmation.open()
            }
        }
    }

    SettingsGroup {
        visible: UpdateSettings.packages.length > 0

        Repeater {
            model: UpdateSettings.packages

            SettingRow {
                required property var modelData
                required property int index
                divider: index > 0
                title: modelData.name
                description: modelData.installed ? modelData.installed + " → " + modelData.version
                    : modelData.version + (modelData.arch ? " · " + modelData.arch : "")
                        + (modelData.blocked ? " · Mise à jour bloquée" : "")
            }
        }
    }
}
