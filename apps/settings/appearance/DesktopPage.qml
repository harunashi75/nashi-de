import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

// Calme : il n'y a presque rien à régler sur le bureau. L'écran de repos et
// la ligne d'intention sont toujours là.
ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Bureau")
        subtitle: qsTr("L’écran de repos et la ligne d’intention")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("La ligne se cache devant une fenêtre maximisée")
            description: qsTr("La fenêtre prend tout l’écran ; la ligne revient quand le pointeur touche le bas.")

            NSwitch {
                Accessible.name: qsTr("La ligne se cache devant une fenêtre maximisée")
                checked: ThemeManager.autoHideBars
                onToggled: value => ThemeManager.autoHideBars = value
            }
        }
    }
}
