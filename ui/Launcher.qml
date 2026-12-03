pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Lanceur (maquette Nashi DE 1.3 : #launcher), ouvert par le bouton ◉
// du dock : recherche, « Applications », la grille des apps, puis
// « Session locale » et le bouton Paramètres.
// Les applications sont rangées par catégorie ; une recherche donne une
// seule grille. Clic : lancer ; clic droit : menu (ouvrir, épingler).
Rectangle {
    id: launcherRoot

    signal closeRequested()
    property int maximumHeight: 560
    property var recentApps: []
    property var sections: []
    readonly property bool searching: searchInput.text.trim() !== ""

    // Application visée par le menu du clic droit
    property string menuAppId: ""

    function showMenu(tile: Item, desktopId: string, x: real, y: real) {
        menuAppId = desktopId
        const point = tile.mapToItem(launcherRoot, x, y)
        appMenu.pinned = FavoritesManager.isFavorite(desktopId)
        appMenu.popup(launcherRoot, point.x, point.y)
    }

    Connections {
        target: AppListModel

        function onDataChanged() {
            launcherRoot.recentApps = AppListModel.recentApplications()
        }

        function onModelReset() {
            launcherRoot.sections = AppListModel.sections()
            launcherRoot.recentApps = AppListModel.recentApplications()
        }
    }

    width: 560
    implicitHeight: column.implicitHeight + 40

    radius: 28
    color: Theme.panelColor

    border.color: Theme.borderColor
    border.width: 1

    // Remet la recherche à zéro et donne le focus au champ
    function prepare() {
        appMenu.close()
        recentApps = AppListModel.recentApplications()
        sections = AppListModel.sections()
        browser.contentY = 0
        searchInput.text = ""
        AppFilterModel.searchText = ""
        appGrid.positionViewAtBeginning()
        searchInput.forceActiveFocus()
    }

    // Les clics dans le panneau ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: column

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 20
        }

        spacing: 0

        // ========================================================
        // Recherche
        // ========================================================

        NTextField {
            id: searchInput

            Layout.fillWidth: true
            implicitHeight: 44
            placeholderText: "Rechercher une application…"
            selectByMouse: true

            onTextChanged: AppFilterModel.searchText = text

            // Entrée : lance la première app trouvée
            Keys.onReturnPressed: appGrid.launchFirst()
            Keys.onEnterPressed: appGrid.launchFirst()
            Keys.onEscapePressed: launcherRoot.closeRequested()
        }

        // ========================================================
        // « Applications »
        // ========================================================

        RowLayout {
            id: heading
            Layout.fillWidth: true
            Layout.topMargin: 10
            Layout.bottomMargin: 10

            Text {
                Layout.fillWidth: true

                text: "Applications"
                color: Theme.textColor
                font.pixelSize: 17
                font.weight: Font.Bold
            }

            Text {
                text: "Nashi DE"
                color: Theme.mutedTextColor
                font.pixelSize: 12
            }
        }

        Flow {
            id: recent

            Layout.fillWidth: true
            Layout.bottomMargin: visible ? 10 : 0
            visible: !launcherRoot.searching && launcherRoot.recentApps.length > 0
            spacing: 6

            Repeater {
                model: launcherRoot.recentApps

                delegate: ShellButton {
                    required property var modelData

                    implicitHeight: 28
                    implicitWidth: Math.min(126, implicitContentWidth + 18)
                    text: modelData.name
                    Accessible.description: "Application récente"

                    contentItem: Text {
                        text: modelData.name
                        color: Theme.textColor
                        font.pixelSize: 11
                        elide: Text.ElideRight
                        leftPadding: 8
                        rightPadding: 8
                        verticalAlignment: Text.AlignVCenter
                    }

                    onClicked: {
                        AppLauncher.launch(modelData.desktopId)
                        launcherRoot.closeRequested()
                    }
                }
            }
        }

        // ========================================================
        // Tuiles (maquette : .tiles, minmax(105px, 1fr))
        // ========================================================

        Item {
            id: apps

            readonly property int columns: Math.max(1, Math.floor((width + 10) / 115))
            readonly property real cellWidth: width / columns
            readonly property int cellHeight: 100
            readonly property real availableHeight: Math.max(38, launcherRoot.maximumHeight
                - searchInput.height - heading.height - footer.height
                - (recent.visible ? recent.height + 10 : 0) - 70)

            Layout.fillWidth: true
            // Hauteur stable pendant la recherche, quatre rangées et demie au plus
            Layout.preferredHeight: Math.min(450, availableHeight)

            // Toutes les applications, par catégorie
            Flickable {
                id: browser

                anchors.fill: parent
                visible: !launcherRoot.searching
                contentWidth: width
                contentHeight: sectionColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: NScrollBar {
                    width: 6
                }

                Column {
                    id: sectionColumn

                    width: browser.width

                    Repeater {
                        model: launcherRoot.sections

                        delegate: Column {
                            id: section

                            required property var modelData

                            width: sectionColumn.width

                            Text {
                                text: section.modelData.name
                                color: Theme.mutedTextColor
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                leftPadding: 4
                                topPadding: 4
                                bottomPadding: 8
                            }

                            Grid {
                                columns: apps.columns

                                Repeater {
                                    model: section.modelData.apps

                                    delegate: AppTile {
                                        id: sectionTile

                                        required property var modelData

                                        desktopId: modelData.desktopId
                                        appName: modelData.name
                                        appIcon: modelData.icon
                                        width: apps.cellWidth
                                        height: apps.cellHeight

                                        onLaunched: launcherRoot.closeRequested()
                                        onMenuRequested: (x, y) => launcherRoot.showMenu(sectionTile, desktopId, x, y)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Résultats de la recherche
            GridView {
                id: appGrid

                anchors.fill: parent
                visible: launcherRoot.searching
                cellWidth: apps.cellWidth
                cellHeight: apps.cellHeight
                clip: true
                model: AppFilterModel
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: NScrollBar {
                    width: 6
                }

                function launchFirst() {
                    if (!launcherRoot.searching || count === 0)
                        return

                    currentIndex = 0
                    currentItem.launch()
                }

                delegate: AppTile {
                    id: resultTile

                    width: appGrid.cellWidth
                    height: appGrid.cellHeight

                    onLaunched: launcherRoot.closeRequested()
                    onMenuRequested: (x, y) => launcherRoot.showMenu(resultTile, desktopId, x, y)
                }
            }

            Text {
                anchors.centerIn: parent

                visible: launcherRoot.searching ? appGrid.count === 0 : launcherRoot.sections.length === 0

                text: launcherRoot.searching ? "Aucun résultat" : "Aucune application"

                color: Theme.mutedTextColor
                font.pixelSize: 14
            }
        }

        // ========================================================
        // Session et Paramètres (maquette : .row)
        // ========================================================

        RowLayout {
            id: footer
            Layout.fillWidth: true
            Layout.topMargin: 10

            Row {
                Layout.fillWidth: true
                spacing: 10

                // ◉
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter

                    width: 16
                    height: 16
                    radius: 8

                    color: "transparent"
                    border.color: Theme.accentColor
                    border.width: 2

                    Rectangle {
                        anchors.centerIn: parent
                        width: 7
                        height: 7
                        radius: 3.5
                        color: Theme.accentColor
                    }
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter

                    text: "Session locale"
                    color: Theme.textColor
                    font.pixelSize: 14
                }
            }

            PanelButton {
                text: "Réglages"

                onClicked: {
                    launcherRoot.closeRequested()
                    AppLauncher.openSettings("")
                }
            }
        }
    }

    NMenu {
        id: appMenu

        property bool pinned: false

        NMenuItem {
            text: "Ouvrir"
            onTriggered: {
                AppLauncher.launch(launcherRoot.menuAppId)
                launcherRoot.closeRequested()
            }
        }

        NMenuItem {
            text: appMenu.pinned ? "Retirer du dock" : "Épingler au dock"
            // Nashi Settings a déjà son bouton fixe dans le dock
            visible: launcherRoot.menuAppId !== "org.nashi.Settings"
            onTriggered: FavoritesManager.toggleFavorite(launcherRoot.menuAppId)
        }
    }
}
