// Sélecteur de fenêtres (Alt+Tab) de Nashi DE, chargé par KWin.
// N'utilise que QtQuick, KWin et Kirigami (icônes) : aucun composant
// Plasma. Les couleurs viennent du schéma Nashi (palette système) :
// fenêtre = panneau, bouton = surface, sélection = accent.

import QtQuick
import QtQuick.Window
import org.kde.kwin as KWin
import org.kde.kirigami as Kirigami

KWin.TabBoxSwitcher {
    id: tabBox

    // KWin ne charge pas les catalogues Nashi : français si l'interface
    // est en français, anglais sinon (même règle que les apps)
    readonly property bool french: (Qt.locale().uiLanguages[0] ?? "").startsWith("fr")

    SystemPalette {
        id: colors
        colorGroup: SystemPalette.Active
    }

    // Une Window dans un Item hors fenêtre ne serait jamais montrée :
    // l'Instantiator la crée à part, le temps de l'affichage
    Instantiator {
        active: tabBox.visible

        delegate: Window {
            id: popup

            readonly property int maxWidth: tabBox.screenGeometry.width * 0.9
            readonly property int maxHeight: tabBox.screenGeometry.height * 0.8
            readonly property real screenRatio: tabBox.screenGeometry.height > 0
                ? tabBox.screenGeometry.height / tabBox.screenGeometry.width : 0.5625
            readonly property int columns: Math.max(1, Math.min(grid.count, Math.floor((maxWidth - 36) / grid.cellWidth)))
            readonly property int rows: Math.max(1, Math.ceil(grid.count / columns))

            visible: true
            flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.X11BypassWindowManagerHint
            color: "transparent"

            width: Math.min(maxWidth, columns * grid.cellWidth + 36)
            height: Math.min(maxHeight, rows * grid.cellHeight + 36 + caption.height + 10)
            x: tabBox.screenGeometry.x + (tabBox.screenGeometry.width - width) / 2
            y: tabBox.screenGeometry.y + (tabBox.screenGeometry.height - height) / 2

            // Panneau (maquette : .panel, 28 px d'arrondi)
            Rectangle {
                anchors.fill: parent
                radius: 28
                color: colors.window
                border.width: 1
                border.color: Qt.rgba(colors.windowText.r, colors.windowText.g, colors.windowText.b, 0.12)

                GridView {
                    id: grid

                    readonly property int thumbnailWidth: 220
                    readonly property int thumbnailHeight: Math.round(thumbnailWidth * popup.screenRatio)

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: caption.top
                    anchors.margins: 18
                    anchors.bottomMargin: 10
                    clip: true
                    interactive: false
                    cellWidth: thumbnailWidth + 24
                    cellHeight: thumbnailHeight + 58
                    model: tabBox.model
                    currentIndex: tabBox.currentIndex
                    keyNavigationWraps: true
                    highlightMoveDuration: 0
                    onCurrentIndexChanged: tabBox.currentIndex = currentIndex

                    delegate: Item {
                        id: cell

                        required property int index
                        required property string caption
                        required property var icon
                        required property var windowId
                        required property bool minimized
                        readonly property bool current: GridView.isCurrentItem

                        width: grid.cellWidth
                        height: grid.cellHeight
                        Accessible.name: caption
                        Accessible.role: Accessible.ListItem

                        // Carte (maquette : .tile) ; la fenêtre choisie prend l'accent
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 4
                            radius: 22
                            color: cell.current
                                ? Qt.rgba(colors.highlight.r, colors.highlight.g, colors.highlight.b, 0.22)
                                : mouse.containsMouse ? Qt.lighter(colors.button, 1.15) : colors.button
                            border.width: cell.current ? 2 : 0
                            border.color: colors.highlight

                            Item {
                                id: preview

                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 8
                                height: grid.thumbnailHeight

                                KWin.WindowThumbnail {
                                    anchors.fill: parent
                                    wId: cell.windowId
                                    opacity: cell.minimized ? 0.55 : 1
                                }
                            }

                            Row {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                anchors.bottomMargin: 10
                                spacing: 8

                                Kirigami.Icon {
                                    id: appIcon
                                    width: 20
                                    height: 20
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: cell.icon
                                }
                                Text {
                                    width: parent.width - appIcon.width - parent.spacing
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: cell.caption
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    color: colors.windowText
                                    font.pixelSize: 12
                                    font.weight: cell.current ? Font.DemiBold : Font.Normal
                                }
                            }
                        }

                        MouseArea {
                            id: mouse

                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: tabBox.model.activate(cell.index)
                        }
                    }
                }

                // Titre complet de la fenêtre choisie
                Text {
                    id: caption

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 18
                    anchors.topMargin: 0
                    horizontalAlignment: Text.AlignHCenter
                    text: grid.currentItem ? grid.currentItem.caption : ""
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: colors.windowText
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }

                Text {
                    anchors.centerIn: parent
                    visible: grid.count === 0
                    text: tabBox.french ? "Aucune fenêtre" : "No windows"
                    color: colors.placeholderText
                    font.pixelSize: 14
                }
            }
        }
    }
}
