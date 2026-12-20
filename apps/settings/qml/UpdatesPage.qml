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
    Connections {
        target: AppUpdates
        function onFailed(message) { errorBanner.show(message) }
    }

    // Les logiciels : demandés au Store dès que la page s'ouvre
    Component.onCompleted: {
        if (!AppUpdates.checked)
            AppUpdates.check(false)
    }

    NDialog {
        id: installConfirmation
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, page.width - 24)
        modal: true
        title: qsTr("Installer les mises à jour ?")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: UpdateSettings.install()

        contentItem: Text {
            text: page.terminalUpdate
                ? qsTr("Le programme de mise à jour de la distribution s’ouvrira dans un terminal.")
                : qsTr("PackageKit installera les mises à jour disponibles depuis les dépôts configurés.")
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }

    PageHeader {
        title: qsTr("Mises à jour")
        subtitle: qsTr("Le système et les logiciels")
    }
    ErrorBanner { id: errorBanner }

    SettingsGroup {
        SettingRow {
            title: UpdateSettings.installing ? qsTr("Installation en cours…")
                : UpdateSettings.busy ? qsTr("Recherche en cours…")
                : UpdateSettings.backend === "" ? qsTr("Service de mises à jour indisponible")
                : !UpdateSettings.checked ? qsTr("Mises à jour système")
                : UpdateSettings.packages.length === 0 ? qsTr("Système à jour")
                : qsTr("%n mise(s) à jour disponible(s)", "", UpdateSettings.packages.length)
            description: UpdateSettings.status || (UpdateSettings.progress >= 0 && UpdateSettings.busy
                ? UpdateSettings.progress + " %" : "")

            NButton {
                text: qsTr("Rechercher")
                enabled: !UpdateSettings.busy
                onClicked: {
                    UpdateSettings.check()
                    AppUpdates.check(true)
                }
            }
        }

        SettingRow {
            visible: UpdateSettings.canInstall
            divider: true
            title: qsTr("Installer les mises à jour")

            NButton {
                text: page.terminalUpdate ? qsTr("Ouvrir le programme") : qsTr("Installer")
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
                        + (modelData.blocked ? qsTr(" · Mise à jour bloquée") : "")
            }
        }
    }

    // Les logiciels de Flathub et de l'AUR : le Store les met à jour
    SettingsGroup {
        visible: AppUpdates.available

        SettingRow {
            title: AppUpdates.busy ? qsTr("Mise à jour des logiciels en cours…")
                : AppUpdates.checking ? qsTr("Recherche des logiciels…")
                : !AppUpdates.checked ? qsTr("Logiciels")
                : AppUpdates.apps.length === 0 ? qsTr("Logiciels à jour")
                : qsTr("%n logiciel(s) à mettre à jour", "", AppUpdates.apps.length)
            description: qsTr("Flathub et l’AUR, par le Store")

            Row {
                spacing: 8

                NButton {
                    text: qsTr("Ouvrir le Store")
                    onClicked: AppUpdates.openStore()
                }
                NButton {
                    visible: AppUpdates.apps.length > 0
                    text: qsTr("Mettre à jour")
                    primary: true
                    enabled: !AppUpdates.busy && !AppUpdates.checking
                    onClicked: AppUpdates.updateAll()
                }
            }
        }

        Repeater {
            model: AppUpdates.apps

            SettingRow {
                required property var modelData
                divider: true
                title: modelData.name
                description: modelData.busy ? qsTr("%1 · en cours").arg(modelData.source) : modelData.source
            }
        }
    }
}
