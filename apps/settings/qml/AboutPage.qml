pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// À propos : Nashi et la machine
ColumnLayout {
    spacing: 10

    // Bandeau : badge Nashi (comme celui de l'île) et version
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 150

        radius: 26

        gradient: Gradient {
            orientation: Gradient.Horizontal

            GradientStop { position: 0.0; color: Theme.accentSoftColor }
            GradientStop { position: 1.0; color: Theme.accentSofterColor }
        }

        border.width: 1
        border.color: Theme.hairlineColor

        Row {
            anchors.left: parent.left
            anchors.leftMargin: 26
            anchors.verticalCenter: parent.verticalCenter

            spacing: 22

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter

                width: 78
                height: 78

                radius: 39

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop { position: 0.0; color: Theme.accentColor }
                    GradientStop { position: 1.0; color: Theme.accentSecondaryColor }
                }

                Rectangle {
                    anchors.centerIn: parent

                    width: 24
                    height: 24
                    radius: 12

                    color: Qt.rgba(1, 1, 1, 0.92)
                }
            }

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4

                Text {
                    text: "Nashi DE"
                    color: Theme.textColor
                    font.family: Theme.serifFamily
                    font.pixelSize: 30
                    font.weight: Font.Bold
                }

                Text {
                    text: "Version " + SystemInfo.nashiVersion
                        + " · KWin + Qt " + SystemInfo.qtVersion
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }

                Text {
                    text: "Un bureau doux, fait maison ✨"
                    color: Theme.accentColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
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
}
