pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

// Ce dont Nashi se souvient pour répondre à « qu'est-ce que je faisais mardi ? »
// (src/core/memory.h). Tout reste sur cet ordinateur.
ColumnLayout {
    id: page

    // « Tout oublier » attend un second clic
    property bool confirming: false
    property bool forgotten: false

    spacing: 10

    Connections {
        target: MemorySettings

        function onForgotten() {
            page.forgotten = true
        }

        function onErrorChanged() {
            if (MemorySettings.error !== "")
                errorBanner.show(MemorySettings.error)
        }
    }

    Timer {
        // Sans second clic, la question s'en va
        running: page.confirming
        interval: 5000
        onTriggered: page.confirming = false
    }

    PageHeader {
        title: qsTr("Mémoire")
        subtitle: qsTr("Ce sur quoi tu as travaillé, et quand : activités, fichiers et dossiers, pages web, apps, téléchargements. Ni ce que tu tapes, ni le titre des fenêtres. Tout reste sur cet ordinateur.")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("Retenir ce que je fais")
            description: MemorySettings.paused
                ? qsTr("En pause : rien n’est retenu, même plus tard. Comme « ne retiens rien » dans la ligne.")
                : qsTr("Pour « qu’est-ce que je faisais mardi ? » ou « retrouve le pdf d’hier » dans la ligne.")

            NSwitch {
                Accessible.name: qsTr("Retenir ce que je fais")
                checked: !MemorySettings.paused
                onToggled: value => MemorySettings.setPaused(!value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Garder")
            description: qsTr("Ce qui est plus ancien s’oublie de lui-même.")

            SettingCombo {
                Accessible.name: qsTr("Durée de la mémoire")
                model: MemorySettings.durations
                selectedId: String(MemorySettings.keepDays)
                onChosen: id => MemorySettings.setKeepDays(Number(id))
            }
        }
    }

    SectionLabel { text: qsTr("Ce qui est retenu") }

    SettingsGroup {
        SettingRow {
            title: MemorySettings.count === 0
                ? qsTr("Rien pour l’instant")
                : MemorySettings.count === 1 ? qsTr("Une chose retenue")
                : qsTr("%1 choses retenues").arg(MemorySettings.count)
            description: page.forgotten
                ? qsTr("C’est fait : tout est oublié.")
                : MemorySettings.since !== ""
                    ? qsTr("Depuis le %1. Les fichiers ouverts par les autres apps en font partie.").arg(MemorySettings.since)
                    : qsTr("Les fichiers ouverts par les autres apps en font partie.")

            NButton {
                text: page.confirming ? qsTr("Vraiment tout oublier ?") : qsTr("Tout oublier")
                enabled: MemorySettings.count > 0 || page.confirming
                onClicked: {
                    if (!page.confirming) {
                        page.forgotten = false
                        page.confirming = true
                        return
                    }
                    page.confirming = false
                    MemorySettings.forgetAll()
                }
            }
        }
    }

    ErrorBanner {
        id: errorBanner
    }
}
