import QtQuick
import QtQuick.Layouts
import QtQuick.Window

import NashiKit
import NashiSettings

// Affichage :
// résolution de l'écran, puis la luminosité (même contrôle que le
// shell)
ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Affichage"
    }

    NCard {
        Layout.fillWidth: true

        Text {
            text: "Résolution : "
                + Math.round(Screen.width * Screen.devicePixelRatio)
                + " × "
                + Math.round(Screen.height * Screen.devicePixelRatio)
            color: Theme.textColor
            font.pixelSize: 14
        }
    }

    NCard {
        Layout.fillWidth: true
        Layout.topMargin: 8

        visible: DisplayControl.brightnessAvailable
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            NIcon {
                name: "display-brightness-symbolic"
                tint: Theme.accentTextColor
                size: 20
            }

            Text {
                Layout.fillWidth: true

                text: "Luminosité"
                color: Theme.textColor
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }

            Text {
                text: DisplayControl.brightness + " %"
                color: Theme.mutedTextColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }

        NSlider {
            Layout.fillWidth: true

            accent: Theme.accentColor

            from: 1
            to: 100
            stepSize: 1
            value: DisplayControl.brightness

            onMoved: DisplayControl.setBrightness(Math.round(value))
        }
    }

    SettingsGroup {
        SettingRow {
            visible: !DisplayControl.brightnessAvailable

            title: "Luminosité non réglable"
            description: "Cet écran ne permet pas de régler la luminosité depuis "
                + "le système (souvent le cas des écrans de bureau externes). "
                + "Utilisez les boutons de l'écran."
            iconName: "video-display-symbolic"
        }

        SettingRow {
            divider: !DisplayControl.brightnessAvailable
            title: "Résolution, disposition, mise à l'échelle"
            description: "Gérées par KWin. En attendant une page Nashi, "
                + "elles restent dans les paramètres KDE."
            iconName: "preferences-desktop-display-symbolic"

            NButton {
                text: "Ouvrir"
                onClicked: Qt.openUrlExternally("systemsettings://kcm_kscreen")
            }
        }
    }
}
