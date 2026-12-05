pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// À propos : Nashi et la machine
ColumnLayout {
    spacing: 10

    PageHeader {
        title: "À propos"
        subtitle: "Version, informations système"
    }

    NCard {
        Layout.fillWidth: true
        radius: 23

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Rectangle {
                Layout.preferredWidth: 60
                Layout.preferredHeight: 60
                radius: 16
                color: Qt.tint(Theme.panelColor, Theme.withAlpha(Theme.accentColor, 0.19))

                Text {
                    anchors.centerIn: parent
                    text: "N"
                    color: Theme.accentTextColor
                    font.pixelSize: 30
                    font.bold: true
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    text: "Nashi DE"
                    color: Theme.textColor
                    font.pixelSize: 24
                    font.bold: true
                }

                Text {
                    text: "Version " + SystemInfo.nashiVersion
                        + " · KWin + Qt " + SystemInfo.qtVersion
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }
            }
        }
    }

    SectionLabel {
        text: "Cet ordinateur"
    }

    NCard {
        Layout.fillWidth: true

        spacing: 0

        Repeater {
            model: [
                { label: "Système", value: SystemInfo.osName },
                { label: "Noyau", value: SystemInfo.kernel },
                { label: "Nom de la machine", value: SystemInfo.hostName },
                { label: "Utilisateur", value: SystemInfo.userName },
                { label: "Processeur", value: SystemInfo.cpuModel },
                { label: "Mémoire", value: SystemInfo.memory }
            ]

            delegate: Item {
                id: infoRow

                required property var modelData
                required property int index

                Layout.fillWidth: true
                implicitHeight: 42

                visible: modelData.value !== ""

                Rectangle {
                    visible: infoRow.index > 0

                    anchors.top: parent.top
                    width: parent.width
                    height: 1

                    color: Theme.hairlineColor
                }

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter

                    text: infoRow.modelData.label
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }

                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    width: parent.width * 0.6
                    horizontalAlignment: Text.AlignRight

                    text: infoRow.modelData.value
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
            }
        }
    }

    SectionLabel { text: "Premiers pas" }

    SettingsGroup {
        SettingRow {
            title: "Assistant d’accueil"
            description: "Apparence, fond d’écran, clavier et raccourcis utiles."

            NButton {
                text: "Ouvrir"
                onClicked: WelcomeSettings.openWelcome()
            }
        }
    }
}
