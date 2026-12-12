pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    Component.onCompleted: AiriSettings.refresh()

    PageHeader {
        title: qsTr("Airi")
        subtitle: qsTr("Demande-lui dans la barre : elle agit sur ton ordinateur, sans connexion.")
    }

    Text {
        Layout.fillWidth: true
        visible: text !== ""
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        text: AiriSettings.error
        color: Theme.dangerColor
        font.pixelSize: Theme.fontSmall
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("Robot sur le bureau")
            description: qsTr("Airi se tient à côté de la barre « Demande » : elle écoute, réfléchit et se réjouit avec toi.")

            NSwitch {
                Accessible.name: qsTr("Robot sur le bureau")
                checked: ThemeManager.airiAvatar
                onToggled: value => ThemeManager.airiAvatar = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Dire les notifications")
            description: qsTr("Dans une bulle, à la place de la pastille en haut de l’écran.")

            NSwitch {
                Accessible.name: qsTr("Dire les notifications")
                enabled: ThemeManager.airiAvatar
                checked: ThemeManager.airiNotifications
                onToggled: value => ThemeManager.airiNotifications = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Présence")
            description: qsTr("Ce qu’Airi dit d’elle-même : le chargeur, le réseau, un casque, un téléchargement fini. Rien en mode calme ni en plein écran.")

            SettingCombo {
                width: 220
                Accessible.name: qsTr("Présence")
                enabled: ThemeManager.airiAvatar
                model: [
                    { id: "silent", label: qsTr("Silencieuse") },
                    { id: "discreet", label: qsTr("Discrète") },
                    { id: "chatty", label: qsTr("Bavarde") }
                ]
                selectedId: ThemeManager.airiPresence
                onChosen: id => ThemeManager.airiPresence = id
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Espace de travail")
            description: qsTr("Applications ouvertes par « prépare mon espace de travail », séparées par des virgules.")

            NTextField {
                width: 220
                inCard: true
                text: AiriSettings.workspaceApps
                Accessible.name: qsTr("Applications de l’espace de travail")
                onEditingFinished: {
                    if (text !== AiriSettings.workspaceApps)
                        AiriSettings.setWorkspaceApps(text)
                }
            }
        }

        SettingRow {
            title: qsTr("Historique")
            description: qsTr("Relire, renommer ou supprimer tes conversations, importer et exporter tes données.")
            divider: true

            NButton {
                text: qsTr("Ouvrir")
                onClicked: AiriSettings.openHistory()
            }
        }
    }

    SectionLabel { text: qsTr("Rappels") }

    SettingsGroup {
        SettingRow {
            visible: AiriSettings.reminders.length === 0
            title: qsTr("Aucun rappel en attente")
            description: qsTr("Essaie « rappelle-moi dans 10 minutes de boire ».")
        }

        Repeater {
            model: AiriSettings.reminders

            SettingRow {
                id: reminderRow

                required property var modelData
                required property int index

                title: modelData.text
                description: modelData.time
                divider: index > 0

                NButton {
                    text: qsTr("Annuler")
                    onClicked: AiriSettings.cancelReminder(reminderRow.modelData.text, reminderRow.modelData.stamp)
                }
            }
        }
    }

    SectionLabel { text: qsTr("Souvenirs") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Ajouter un souvenir")

            RowLayout {
                spacing: 8

                NTextField {
                    id: factField
                    Layout.preferredWidth: 220
                    inCard: true
                    placeholderText: qsTr("Ce qu’Airi doit retenir…")
                    Accessible.name: qsTr("Nouveau souvenir")
                    onAccepted: {
                        if (AiriSettings.addFact(text))
                            text = ""
                    }
                }
                NButton {
                    text: qsTr("Retenir")
                    onClicked: factField.accepted()
                }
            }
        }

        Repeater {
            model: AiriSettings.facts

            SettingRow {
                id: factRow

                required property string modelData

                title: modelData
                divider: true

                NButton {
                    text: qsTr("Oublier")
                    onClicked: AiriSettings.removeFact(factRow.modelData)
                }
            }
        }
    }
}
