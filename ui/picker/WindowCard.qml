import QtQuick
import NashiUI
import NashiKit

// Carte d'une fenêtre dans le sélecteur : aperçu symbolique, titre,
// état (active / ouverte / réduite) et boutons réduire / fermer.
//
// `window` : une entrée de TaskManager.windows
// ({ internalId, title, active, minimized, … }).
Rectangle {
    id: card

    required property var window

    // Clic sur l'aperçu : afficher cette fenêtre
    signal selected(string internalId)

    height: 202

    // Tab : la carte, puis ses deux boutons. Entrée : afficher la fenêtre
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: card.window.title !== "" ? card.window.title : qsTr("Fenêtre")
    Accessible.description: card.window.minimized
        ? qsTr("Réduite") : card.window.active ? qsTr("Active") : qsTr("Ouverte")
    Accessible.onPressAction: card.selected(card.window.internalId)
    Keys.onReturnPressed: card.selected(card.window.internalId)
    Keys.onEnterPressed: card.selected(card.window.internalId)
    Keys.onSpacePressed: card.selected(card.window.internalId)

    radius: 15

    color: cardMouse.containsMouse
        ? Qt.rgba(Theme.accentColor.r, Theme.accentColor.g, Theme.accentColor.b, 0.12)
        : Theme.cardColor

    border.width: card.window.active || card.activeFocus ? 2 : 1
    border.color: card.window.active || card.activeFocus
        ? Theme.accentColor : Theme.hairlineColor

    scale: cardMouse.containsMouse ? 1.025 : 1.0

    Behavior on color {
        ColorAnimation {
            duration: 130 * Theme.motionScale
        }
    }

    Behavior on scale {
        NumberAnimation {
            duration: 140 * Theme.motionScale
            easing.type: Easing.OutCubic
        }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 11

        spacing: 8

        // ====================================
        // Aperçu symbolique
        // ====================================

        Rectangle {
            width: parent.width
            height: 96

            radius: 11

            color: Qt.rgba(0.5, 0.5, 0.5, 0.07)

            border.color: Theme.hairlineColor
            border.width: 1

            Text {
                anchors.centerIn: parent

                text: card.window.minimized ? "➖" : "🪟"

                font.pixelSize: 31
            }

            // Pastille « fenêtre active »
            Rectangle {
                visible: card.window.active

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 8

                width: 8
                height: 8

                radius: 4

                color: Theme.accentColor
            }

            MouseArea {
                anchors.fill: parent

                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: card.selected(card.window.internalId)
            }
        }

        // ====================================
        // Nom
        // ====================================

        Text {
            width: parent.width

            text: card.window.title !== "" ? card.window.title : qsTr("Fenêtre")

            color: Theme.textColor

            font.pixelSize: 12
            font.bold: card.window.active

            elide: Text.ElideRight
            maximumLineCount: 1
        }

        // ====================================
        // État + contrôles
        // ====================================

        Row {
            width: parent.width
            height: 30

            spacing: 6

            Row {
                width: parent.width - controlsRow.width - 6

                anchors.verticalCenter: parent.verticalCenter

                spacing: 5

                Text {
                    visible: card.window.active

                    text: "●"
                    color: Theme.accentTextColor

                    font.pixelSize: 8

                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: card.window.minimized
                        ? qsTr("Réduite")
                        : card.window.active ? qsTr("Active") : qsTr("Ouverte")

                    color: card.window.active ? Theme.accentTextColor : Theme.mutedTextColor

                    font.pixelSize: 9

                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            Row {
                id: controlsRow

                height: 28
                spacing: 5

                // Réduire / restaurer
                WindowCardButton {
                    label: card.window.minimized ? qsTr("Restaurer") : qsTr("Réduire")
                    glyph: card.window.minimized ? "➕" : "➖"
                    glyphColor: card.window.minimized ? Theme.accentColor : Theme.mutedTextColor
                    glyphSize: card.window.minimized ? 15 : 11

                    onClicked: {
                        if (card.window.minimized)
                            TaskManager.restoreWindow(card.window.internalId)
                        else
                            TaskManager.minimizeWindow(card.window.internalId)
                    }
                }

                // Fermer
                WindowCardButton {
                    id: closeButton

                    label: qsTr("Fermer")
                    glyph: "✖️"
                    glyphColor: closeButton.hovered ? "#ff6666" : Theme.mutedTextColor
                    glyphSize: 13
                    glyphBold: true

                    hoverColor: Qt.rgba(1.0, 0.25, 0.25, 0.18)
                    hoverBorderColor: Qt.rgba(1.0, 0.35, 0.35, 0.55)

                    onClicked: TaskManager.closeWindow(card.window.internalId)
                }
            }
        }
    }

    // Survol de toute la carte (sans capter les clics)
    MouseArea {
        id: cardMouse

        anchors.fill: parent

        hoverEnabled: true
        acceptedButtons: Qt.NoButton
    }
}
