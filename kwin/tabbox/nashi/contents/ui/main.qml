// Passer (Alt+Tab) de Nashi, en Calme (design/Nashi_alt_tab.html, piste D) :
// l'écran se voile, la fenêtre choisie vient en grand au centre, et toutes
// les autres sont des tuiles en colonne à droite. Tab passe à la suivante,
// relâcher Alt ouvre. Pas d'icônes, pas de boutons.
//
// Chargé par KWin : n'utilise que QtQuick et KWin, aucun composant Plasma.
// Les couleurs viennent du schéma Nashi (palette système) : fenêtre =
// papier, texte = encre, texte d'aide = gris doux, lien = lumière.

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

    function appLabel(app, minimized) {
        const state = french ? "réduite" : "minimized"
        return !minimized ? app : app ? app + " · " + state : state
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

            // La tuile choisie : son titre, son image
            readonly property var chosen: list.currentItem

            // Un pilote graphique qui redémarre ne doit pas emporter KWin
            onSceneGraphError: () => {}

            x: tabBox.screenGeometry.x
            y: tabBox.screenGeometry.y
            width: tabBox.screenGeometry.width
            height: tabBox.screenGeometry.height

            // Le voile : le travail se devine à peine derrière
            Rectangle {
                anchors.fill: parent
                color: colors.window.hslLightness < 0.5 ? Qt.darker(colors.window, 1.25) : colors.window
                opacity: 0
                NumberAnimation on opacity { to: 0.97; duration: 220 }
            }

            // La grande fenêtre au centre : on la reconnaît d'un coup
            Item {
                id: stage

                anchors { left: parent.left; right: column.left; top: parent.top; bottom: parent.bottom }
                visible: list.count > 0

                readonly property real roomWidth: width * 0.82
                readonly property real roomHeight: height - 210

                Item {
                    id: preview

                    // Jamais plus grande que la vraie fenêtre
                    readonly property real fit: thumbnail.implicitWidth > 0 && thumbnail.implicitHeight > 0
                        ? Math.min(1, stage.roomWidth / thumbnail.implicitWidth, stage.roomHeight / thumbnail.implicitHeight) : 0

                    anchors.horizontalCenter: parent.horizontalCenter
                    y: (stage.height - height - 80) / 2
                    width: Math.round(thumbnail.implicitWidth * fit)
                    height: Math.round(thumbnail.implicitHeight * fit)
                    opacity: popup.chosen && popup.chosen.minimized ? 0.6 : 1

                    KWin.WindowThumbnail {
                        id: thumbnail

                        anchors.fill: parent
                        wId: popup.chosen ? popup.chosen.windowId : ""
                        onWIdChanged: arrive.restart()
                    }

                    NumberAnimation {
                        id: arrive

                        target: preview
                        property: "scale"
                        from: 0.97
                        to: 1
                        duration: 180
                        easing.type: Easing.OutCubic
                    }

                    TapHandler { onTapped: tabBox.model.activate(list.currentIndex) }
                }

                Text {
                    id: title

                    anchors { top: preview.bottom; topMargin: 24; horizontalCenter: parent.horizontalCenter }
                    width: stage.roomWidth
                    horizontalAlignment: Text.AlignHCenter
                    text: popup.chosen ? popup.chosen.parts.name : ""
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: colors.windowText
                    font.pixelSize: 24
                    font.weight: Font.Light
                }

                Text {
                    anchors { top: title.bottom; topMargin: 6; horizontalCenter: parent.horizontalCenter }
                    text: popup.chosen ? tabBox.appLabel(popup.chosen.parts.app, popup.chosen.minimized) : ""
                    textFormat: Text.PlainText
                    color: colors.placeholderText
                    font.pixelSize: 13
                }
            }

            // Toutes les fenêtres, en colonne : on voit tout et on vise
            Item {
                id: column

                // Les tuiles se serrent quand il y en a beaucoup, puis la
                // colonne défile avec la choisie
                readonly property int tile: Math.round(Math.max(70, Math.min(popup.height * 0.15,
                    (popup.height - 48) / Math.max(1, list.count) - 44)))
                readonly property int tileWidth: Math.round(popup.height * 0.15 * 1.7)

                anchors { right: parent.right; rightMargin: popup.width * 0.03; top: parent.top; bottom: parent.bottom }
                width: tileWidth + 40

                ListView {
                    id: list

                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: Math.min(contentHeight, popup.height - 48)
                    clip: true
                    focus: true
                    interactive: false
                    // Sans cela, une liste non interactive ignore ↑ ↓
                    keyNavigationEnabled: true
                    model: tabBox.model
                    currentIndex: tabBox.currentIndex
                    keyNavigationWraps: true
                    highlightRangeMode: ListView.ApplyRange
                    preferredHighlightBegin: (height - column.tile - 44) / 2
                    preferredHighlightEnd: (height + column.tile + 44) / 2
                    highlightMoveDuration: 180
                    onCurrentIndexChanged: tabBox.currentIndex = currentIndex

                    // ↑ ↓ viennent de la liste ; ← → font pareil
                    Keys.onLeftPressed: decrementCurrentIndex()
                    Keys.onRightPressed: incrementCurrentIndex()

                    delegate: Item {
                        id: row

                        required property int index
                        required property string caption
                        required property bool minimized
                        required property var windowId
                        readonly property bool current: ListView.isCurrentItem
                        readonly property var parts: tabBox.split(caption)

                        width: list.width
                        height: column.tile + 44
                        Accessible.name: caption
                        Accessible.role: Accessible.ListItem

                        Item {
                            id: tile

                            readonly property real fit: small.implicitWidth > 0 && small.implicitHeight > 0
                                ? Math.min(column.tileWidth / small.implicitWidth, column.tile / small.implicitHeight) : 0

                            width: Math.round(small.implicitWidth * fit)
                            height: Math.round(small.implicitHeight * fit)
                            x: (row.width - width) / 2 - (row.current ? 10 : 0)
                            y: 8 + (column.tile - height) / 2
                            opacity: row.minimized ? 0.5 : row.current || mouse.containsMouse ? 1 : 0.8

                            Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
                            Behavior on opacity { NumberAnimation { duration: 180 } }

                            KWin.WindowThumbnail {
                                id: small

                                anchors.fill: parent
                                wId: row.windowId
                            }
                        }

                        // Le contour, un peu à l'écart : les coins de la fenêtre restent
                        // entiers. Pâle ailleurs, pour une fenêtre de la couleur du voile
                        Rectangle {
                            anchors { fill: tile; margins: row.current ? -5 : -1 }
                            color: "transparent"
                            radius: row.current ? 12 : 4
                            opacity: row.current ? 1 : 0.15
                            border { width: row.current ? 2 : 1; color: row.current ? popup.palette.link : colors.windowText }
                        }

                        Text {
                            anchors { bottom: parent.bottom; bottomMargin: 8; horizontalCenter: parent.horizontalCenter }
                            width: Math.min(implicitWidth, column.tileWidth)
                            text: tabBox.appLabel(row.parts.app || row.parts.name, row.minimized)
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            color: row.current || mouse.containsMouse ? colors.windowText : colors.placeholderText
                            font.pixelSize: 13
                        }

                        MouseArea {
                            id: mouse

                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: tabBox.model.activate(row.index)
                        }
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: tabBox.french ? "Rien d’ouvert." : "Nothing open."
                color: colors.placeholderText
                font.pixelSize: 15
            }
        }
    }
}
