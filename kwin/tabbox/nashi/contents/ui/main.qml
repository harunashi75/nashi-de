// Passer (Alt+Tab) de Nashi, en Calme (design/calme/apps.html) : l'écran
// se voile, et les fenêtres ouvertes sont une courte liste de mots au
// milieu. Tab passe à la suivante, relâcher Alt ouvre. Pas de vignettes,
// pas d'icônes.
//
// Chargé par KWin : n'utilise que QtQuick et KWin, aucun composant Plasma.
// Les couleurs viennent du schéma Nashi (palette système) : fenêtre =
// papier, texte = encre, texte d'aide = gris doux, sélection = lumière.

import QtQuick
import QtQuick.Window
import org.kde.kwin as KWin

KWin.TabBoxSwitcher {
    id: tabBox

    // KWin ne charge pas les catalogues Nashi : français si l'interface
    // est en français, anglais sinon (même règle que les apps)
    readonly property bool french: (Qt.locale().uiLanguages[0] ?? "").startsWith("fr")

    SystemPalette {
        id: colors
        colorGroup: SystemPalette.Active
    }

    // « Thèse — Nashi PDF » : la chose à gauche, l'app à droite, en pâle
    function split(caption) {
        const parts = caption.split(/ [—–-] /)
        if (parts.length < 2)
            return { name: caption, app: "" }
        const app = parts.pop()
        return { name: parts.join(" — "), app: app }
    }

    // Une Window dans un Item hors fenêtre ne serait jamais montrée :
    // l'Instantiator la crée à part, le temps de l'affichage
    Instantiator {
        active: tabBox.visible

        delegate: Window {
            id: popup

            visible: true
            flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.X11BypassWindowManagerHint
            color: "transparent"

            x: tabBox.screenGeometry.x
            y: tabBox.screenGeometry.y
            width: tabBox.screenGeometry.width
            height: tabBox.screenGeometry.height

            // Le voile : le travail reste deviné derrière
            Rectangle {
                anchors.fill: parent
                color: Qt.darker(colors.window, 1.25)
                opacity: 0
                NumberAnimation on opacity { to: 0.94; duration: 220 }
            }

            Column {
                id: box

                anchors.centerIn: parent
                width: Math.min(560, popup.width * 0.8)
                spacing: 0

                Text {
                    text: tabBox.french ? "PASSER" : "SWITCH"
                    color: colors.placeholderText
                    font.pixelSize: 12
                    font.letterSpacing: 2.4
                    bottomPadding: 14
                }

                ListView {
                    id: list

                    width: parent.width
                    height: Math.min(contentHeight, popup.height * 0.6)
                    clip: true
                    interactive: false
                    model: tabBox.model
                    currentIndex: tabBox.currentIndex
                    keyNavigationWraps: true
                    highlightMoveDuration: 0
                    onCurrentIndexChanged: tabBox.currentIndex = currentIndex

                    delegate: Item {
                        id: row

                        required property int index
                        required property string caption
                        required property bool minimized
                        readonly property bool current: ListView.isCurrentItem
                        readonly property var parts: tabBox.split(caption)

                        width: list.width
                        height: 50
                        Accessible.name: caption
                        Accessible.role: Accessible.ListItem

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: row.current ? 10 : 0
                            anchors.right: app.left
                            anchors.rightMargin: 24
                            anchors.verticalCenter: parent.verticalCenter
                            text: row.parts.name
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            color: row.current || mouse.containsMouse ? colors.windowText : colors.placeholderText
                            opacity: row.minimized && !row.current ? 0.6 : 1
                            font.pixelSize: 19
                            font.weight: Font.Light

                            Behavior on anchors.leftMargin { NumberAnimation { duration: 200 } }
                        }

                        Text {
                            id: app

                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: row.minimized ? (row.parts.app ? row.parts.app + (tabBox.french ? " · réduite" : " · minimized")
                                                                 : (tabBox.french ? "réduite" : "minimized"))
                                                : row.parts.app
                            textFormat: Text.PlainText
                            color: row.current ? colors.highlight : colors.placeholderText
                            opacity: row.current ? 1 : 0.7
                            font.pixelSize: 13
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            height: 1
                            color: colors.windowText
                            opacity: 0.1
                        }

                        MouseArea {
                            id: mouse

                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: tabBox.model.activate(row.index)
                        }
                    }
                }

                Text {
                    visible: list.count === 0
                    topPadding: 8
                    text: tabBox.french ? "Rien d’ouvert." : "Nothing open."
                    color: colors.placeholderText
                    font.pixelSize: 15
                }

                Text {
                    topPadding: 16
                    text: tabBox.french ? "Tab passe à la suivante · relâche pour ouvrir"
                                        : "Tab moves to the next · release to open"
                    color: colors.placeholderText
                    opacity: 0.7
                    font.pixelSize: 12
                }
            }
        }
    }
}
