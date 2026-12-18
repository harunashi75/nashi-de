pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

// Les réglages de Nashi Web (nashi-web), le navigateur de Nashi OS. Le moteur
// de recherche vaut aussi pour la ligne (« cherche des recettes sur le web »).
ColumnLayout {
    id: page

    // Les données viennent d'être effacées
    property bool erased: false

    spacing: 10

    Connections {
        target: WebSettings

        function onCleared() {
            page.erased = true
        }
    }

    PageHeader {
        title: qsTr("Web")
        subtitle: qsTr("Nashi Web, le navigateur de Nashi OS")
    }

    SectionLabel { text: qsTr("Recherche") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Moteur de recherche")
            description: qsTr("Pour ce que tu tapes dans une page, et pour « cherche … sur le web » dans la ligne.")

            SettingCombo {
                Accessible.name: qsTr("Moteur de recherche")
                model: WebSettings.engines
                selectedId: WebSettings.searchEngine
                onChosen: id => WebSettings.setSearchEngine(id)
            }
        }
    }

    SectionLabel { text: qsTr("Vie privée") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Garder mes connexions")
            description: qsTr("Cookies et sessions restent d’une fois sur l’autre. Éteint, Nashi Web oublie tout à sa fermeture ; s’applique à la prochaine ouverture.")

            NSwitch {
                Accessible.name: qsTr("Garder mes connexions")
                checked: WebSettings.keepLogins
                onToggled: value => WebSettings.setKeepLogins(value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Effacer les données")
            description: page.erased
                ? qsTr("C’est fait : cookies, connexions et cache sont effacés.")
                : qsTr("Cookies, connexions et cache. Les pages ouvertes de Nashi Web se ferment.")

            NButton {
                text: qsTr("Effacer")
                onClicked: {
                    page.erased = false
                    WebSettings.clearData()
                }
            }
        }
    }
}
