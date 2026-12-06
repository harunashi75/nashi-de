pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiSettings

ColumnLayout {
    spacing: 10

    Component.onCompleted: DefaultApps.refresh()

    Connections {
        target: DefaultApps
        function onFailed(message) { errorBanner.show(message) }
    }

    PageHeader {
        title: qsTr("Applications par défaut")
        subtitle: qsTr("Applications utilisées dans cette session pour ouvrir les liens et fichiers.")
    }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        Repeater {
            model: DefaultApps.categories

            SettingRow {
                id: category
                required property var modelData
                required property int index

                title: modelData.title
                divider: index > 0
                description: modelData.choices.length === 0 ? qsTr("Aucune application compatible.") : ""

                SettingCombo {
                    visible: count > 0
                    enabled: !DefaultApps.busy
                    Accessible.name: category.title
                    model: category.modelData.choices
                    selectedId: category.modelData.selected
                    placeholder: category.modelData.mixed ? qsTr("Plusieurs applications") : qsTr("Sélectionner une application")
                    onChosen: id => DefaultApps.select(category.modelData.id, id)
                }
            }
        }
    }
}
