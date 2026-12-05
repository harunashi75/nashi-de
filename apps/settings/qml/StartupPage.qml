pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Démarrage : applications ouvertes à la connexion, écran de connexion
ColumnLayout {
    id: page

    spacing: 10

    PageHeader {
        title: "Démarrage"
        subtitle: "Applications ouvertes à la connexion et écran de connexion"
    }

    ErrorBanner {
        id: errorBanner
    }

    Connections {
        target: AutostartSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    SectionLabel { text: "Applications au démarrage" }

    SettingsGroup {
        Repeater {
            model: AutostartSettings.entries

            delegate: SettingRow {
                id: entryRow

                required property var modelData
                required property int index

                divider: index > 0
                title: modelData.name
                // Une description qui répète le nom n'apprend rien : la commande
                description: modelData.comment !== "" && modelData.comment !== modelData.name
                    ? modelData.comment : modelData.command
                leading: Component {
                    Rectangle {
                        implicitWidth: 36
                        implicitHeight: 36
                        radius: 12
                        color: Theme.accentSoftColor

                        NIcon {
                            anchors.centerIn: parent
                            name: entryRow.modelData.icon !== "" ? entryRow.modelData.icon
                                : "application-x-executable-symbolic"
                            // Icône d'application en couleurs ; glyphe Nashi sinon
                            tint: entryRow.modelData.icon !== "" ? "transparent" : Theme.accentTextColor
                            size: 22
                        }
                    }
                }

                Row {
                    spacing: 10

                    NWindowButton {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: entryRow.modelData.removable
                        iconSource: "qrc:/qt/qml/NashiKit/icons/window-close.svg"
                        Accessible.name: "Retirer " + entryRow.modelData.name
                        onClicked: AutostartSettings.remove(entryRow.modelData.id)
                    }
                    NSwitch {
                        anchors.verticalCenter: parent.verticalCenter
                        Accessible.name: "Ouvrir " + entryRow.modelData.name + " à la connexion"
                        checked: entryRow.modelData.enabled
                        onToggled: value => AutostartSettings.setEnabled(entryRow.modelData.id, value)
                    }
                }
            }
        }

        SettingRow {
            divider: AutostartSettings.entries.length > 0
            title: AutostartSettings.entries.length > 0 ? "Ajouter" : "Aucune application au démarrage"
            description: "Une application installée, ou un script exécutable."
            iconName: "system-run-symbolic"

            Row {
                spacing: 8

                NButton {
                    text: "Application…"
                    onClicked: appDialog.start()
                }
                NButton {
                    text: "Script…"
                    onClicked: scriptDialog.open()
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true

        text: "Les services du système (portefeuille, méthode de saisie…) démarrent toujours et ne sont pas listés."
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    SectionLabel { text: "Connexion" }

    SettingsGroup {
        SettingRow {
            title: "Écran de connexion"
            description: "Géré par KDE (Plasma Login Manager)."
            iconName: "preferences-system-login-symbolic"

            NButton {
                text: "Configurer"
                onClicked: {
                    if (!StartupSettings.openLogin())
                        errorBanner.show("Impossible d’ouvrir les réglages de Plasma Login Manager.")
                }
            }
        }
    }

    AutostartAppDialog { id: appDialog }

    FileDialog {
        id: scriptDialog

        title: "Choisir un script"
        onAccepted: AutostartSettings.addScript(selectedFile)
    }
}
