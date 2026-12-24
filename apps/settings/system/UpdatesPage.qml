import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Les mises à jour : tout se passe dans le Store
ColumnLayout {
    id: page

    spacing: 10

    Connections {
        target: AppUpdates
        function onFailed(message) { errorBanner.show(message) }
    }

    // Demandées au Store dès que la page s'ouvre
    Component.onCompleted: AppUpdates.check(false)

    PageHeader {
        title: qsTr("Mises à jour")
        subtitle: qsTr("Le système et les logiciels, au même endroit : le Store")
    }
    ErrorBanner { id: errorBanner }

    SettingsGroup {
        SettingRow {
            title: !AppUpdates.available ? qsTr("Le Store n’est pas installé")
                : AppUpdates.checking ? qsTr("Recherche en cours…")
                : !AppUpdates.checked ? qsTr("Mises à jour")
                : AppUpdates.count === 0 ? qsTr("Tout est à jour")
                : qsTr("%n mise(s) à jour disponible(s)", "", AppUpdates.count)
            description: qsTr("Nashi regarde une fois par jour et te le dit au plus une fois par semaine. Rien ne s’installe sans toi.")

            Row {
                spacing: 8

                NButton {
                    text: qsTr("Rechercher")
                    enabled: AppUpdates.available && !AppUpdates.checking
                    onClicked: AppUpdates.check(true)
                }
                NButton {
                    text: qsTr("Ouvrir le Store")
                    primary: true
                    enabled: AppUpdates.available
                    onClicked: AppUpdates.openStore()
                }
            }
        }
    }
}
