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
        subtitle: qsTr("Demande-lui dans la ligne : elle agit sur ton ordinateur, sans connexion.")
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
            title: qsTr("Présence")
            description: qsTr("Ce qu’Airi remarque et dit dans la ligne : un appareil branché, la batterie, le réseau, un téléchargement fini. Silencieuse ne dit rien ; bavarde salue aussi, remarque qu’il se fait tard et propose une pause.")

            SettingCombo {
                Accessible.name: qsTr("Présence d’Airi")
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

    SectionLabel { text: qsTr("Ce que tu lui as appris") }

    SettingsGroup {
        // La langue de Nashi n'a pas de lexique : Airi apprend phrase par phrase
        SettingRow {
            visible: AiriSettings.missingLexicon !== ""
            title: qsTr("Airi ne connaît pas encore cette langue : %1").arg(AiriSettings.missingLexicon)
            description: qsTr("Elle comprend le français et l’anglais. Dans ta langue, elle apprend tes phrases une à une : quand elle ne comprend pas, choisis ce que tu voulais. Un lexique de cette langue peut être ajouté à Nashi, sans code.")
        }

        SettingRow {
            divider: AiriSettings.missingLexicon !== ""
            visible: AiriSettings.learned.length === 0
            title: qsTr("Rien pour l’instant")
            description: qsTr("Quand Airi ne comprend pas une phrase, elle te demande ce que tu voulais. Elle retient ta réponse, dans ta langue, et la comprend ensuite.")
        }

        Repeater {
            model: AiriSettings.learned

            SettingRow {
                id: learnedRow

                required property var modelData
                required property int index

                title: "« " + modelData.phrase + " »"
                description: modelData.action
                divider: index > 0

                NButton {
                    text: qsTr("Oublier")
                    onClicked: AiriSettings.forgetLearned(learnedRow.modelData.phrase)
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
