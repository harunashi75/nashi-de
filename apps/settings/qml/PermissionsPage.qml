pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    Component.onCompleted: PermissionSettings.refresh()

    PageHeader {
        title: qsTr("Permissions")
        subtitle: qsTr("Quand un programme qui n’est pas Nashi demande une action sensible (éteindre, fermer des applications…), Nashi te pose la question. Voici ceux que tu as toujours autorisés.")
    }

    SettingsGroup {
        SettingRow {
            visible: PermissionSettings.programs.length === 0
            title: qsTr("Aucun programme autorisé")
            description: qsTr("Choisis « Toujours autoriser » quand Nashi te pose la question pour qu’un programme apparaisse ici.")
        }

        Repeater {
            model: PermissionSettings.programs

            SettingRow {
                id: programRow

                required property var modelData
                required property int index

                title: modelData.name
                description: modelData.grants.map(grant => grant.title).join(", ") + "\n" + modelData.program
                divider: index > 0

                NButton {
                    text: qsTr("Retirer")
                    Accessible.name: qsTr("Retirer les permissions de %1").arg(programRow.modelData.name)
                    onClicked: PermissionSettings.revoke(programRow.modelData.program)
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 4
        wrapMode: Text.Wrap
        text: qsTr("Les composants de Nashi (barre « Demande », Airi) posent eux-mêmes leurs questions et n’apparaissent pas ici.")
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
    }
}
