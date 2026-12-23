pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

// Le moteur de recherche de « cherche … sur le web » dans la ligne.
ColumnLayout {
    id: page

    spacing: 10

    PageHeader {
        title: qsTr("Web")
        subtitle: qsTr("La recherche depuis la ligne")
    }

    SectionLabel { text: qsTr("Recherche") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Moteur de recherche")
            description: qsTr("Pour « cherche … sur le web » dans la ligne. Firefox garde ses propres réglages.")

            SettingCombo {
                Accessible.name: qsTr("Moteur de recherche")
                model: WebSettings.engines
                selectedId: WebSettings.searchEngine
                onChosen: id => WebSettings.setSearchEngine(id)
            }
        }
    }
}
