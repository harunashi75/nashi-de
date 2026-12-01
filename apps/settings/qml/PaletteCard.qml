import QtQuick
import QtQuick.Layouts

import NashiKit

// Carte d'accent : aperçu du bureau Nashi DE 1.1 (fond nuit, barre en
// pilule, dock) teinté par l'accent, son nom, et un liseré d'accent
// quand elle est choisie.
Rectangle {
    id: card

    property string paletteId: ""
    property string name: ""
    property color accent: Theme.accentColor

    readonly property bool selected: ThemeManager.palette === paletteId

    Layout.fillWidth: true
    implicitHeight: 128

    radius: Theme.radiusMedium

    color: mouse.containsMouse && !selected
        ? Theme.surfaceHoverColor
        : Theme.cardColor

    border.width: 2
    border.color: selected ? accent : "transparent"

    Behavior on border.color {
        ColorAnimation {
            duration: Theme.motionFast
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10

        spacing: 8

        // Aperçu : le fond par défaut en miniature
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true

            radius: 12
            clip: true

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop { position: 0.0; color: "#202b50" }
                GradientStop { position: 0.6; color: "#514269" }
                GradientStop { position: 1.0; color: "#171e39" }
            }

            // Barre du haut
            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 6
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 6
                anchors.rightMargin: 6

                height: 8
                radius: 4

                color: "#20212b"
            }

            // Dock : lanceur, puis une app ouverte à l'accent
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 6

                width: dockRow.implicitWidth + 8
                height: 14
                radius: 7

                color: "#20212b"

                Row {
                    id: dockRow

                    anchors.centerIn: parent
                    spacing: 3

                    Repeater {
                        model: 4

                        Rectangle {
                            required property int index

                            width: 8
                            height: 8
                            radius: 3

                            color: index === 0 ? card.accent : "#2c2e3b"
                        }
                    }
                }
            }

            // Coche
            Rectangle {
                visible: card.selected

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.topMargin: 18
                anchors.rightMargin: 6

                width: 20
                height: 20
                radius: 10

                color: card.accent

                Text {
                    anchors.centerIn: parent

                    text: "✓"
                    color: Theme.inkColor
                    font.pixelSize: 11
                    font.weight: Font.Bold
                }
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter

            text: card.name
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
