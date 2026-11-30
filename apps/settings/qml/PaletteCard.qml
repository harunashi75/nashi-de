import QtQuick
import QtQuick.Layouts

import NashiKit

// Carte de palette (maquette : .theme-card) : aperçu en dégradé, nom,
// liseré d'accent et coche quand elle est choisie.
Rectangle {
    id: card

    property string paletteId: ""
    property string emoji: ""
    property string name: ""
    property color accent: "#d66fa2"
    property color accentSecondary: "#f6b9d1"

    readonly property bool selected: ThemeManager.palette === paletteId

    Layout.fillWidth: true
    implicitHeight: 150

    radius: 22

    color: selected ? Theme.strongGlassColor : Theme.cardColor

    border.width: selected ? 2 : 1
    border.color: selected ? accent : Theme.hairlineColor

    transform: Translate {
        y: mouse.containsMouse && !card.selected ? -3 : 0

        Behavior on y {
            NumberAnimation {
                duration: 180 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }
    }

    Behavior on border.color {
        ColorAnimation {
            duration: Theme.motionFast
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12

        spacing: 10

        // Aperçu : dégradé de la palette, avec une mini « île » et un
        // mini dock
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true

            radius: 15

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop { position: 0.0; color: card.accentSecondary }
                GradientStop { position: 1.0; color: Qt.lighter(card.accentSecondary, 1.12) }
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 8

                width: parent.width * 0.38
                height: 9
                radius: 5

                color: "#2b2033"
                opacity: 0.85
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8

                width: parent.width * 0.6
                height: 14
                radius: 6

                color: Qt.rgba(1, 1, 1, 0.75)

                Row {
                    anchors.centerIn: parent
                    spacing: 4

                    Repeater {
                        model: 4

                        Rectangle {
                            required property int index

                            width: 7
                            height: 7
                            radius: 3.5
                            color: index === 0 ? card.accent : Qt.rgba(0, 0, 0, 0.15)
                        }
                    }
                }
            }

            // Coche
            Rectangle {
                visible: card.selected

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 7

                width: 22
                height: 22
                radius: 11

                color: card.accent
                border.width: 2
                border.color: "white"

                Text {
                    anchors.centerIn: parent

                    text: "✓"
                    color: "white"
                    font.pixelSize: 12
                    font.weight: Font.Bold
                }
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter

            text: card.emoji + "  " + card.name
            color: card.selected ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: ThemeManager.palette = card.paletteId
    }
}
