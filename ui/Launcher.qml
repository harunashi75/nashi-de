import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Lanceur (maquette Nashi DE 1.1 : #launcher), ouvert par le bouton ◉
// du dock : recherche, « Applications », la grille des apps, puis
// « Session locale » et le bouton Paramètres.
// Clic : lancer ; clic droit sur une app : l'épingler au dock.
Rectangle {
    id: launcherRoot

    signal closeRequested()

    width: 560
    implicitHeight: column.implicitHeight + 40

    radius: 28
    color: Theme.panelColor

    border.color: Theme.borderColor
    border.width: 1

    // Remet la recherche à zéro et donne le focus au champ
    function prepare() {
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

        TextField {
            id: searchInput

            Layout.fillWidth: true
            implicitHeight: 48

            leftPadding: 16
            rightPadding: 16

            placeholderText: "Rechercher une application…"
            placeholderTextColor: Theme.mutedTextColor

            color: Theme.textColor
            selectionColor: Theme.accentColor
            selectedTextColor: Theme.inkColor
            font.pixelSize: 14

            selectByMouse: true

            background: Rectangle {
                radius: Theme.radiusPill
                color: Theme.surfaceColor
            }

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

        // ========================================================
        // Tuiles (maquette : .tiles, minmax(105px, 1fr))
        // ========================================================

        GridView {
            id: appGrid

            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(
                Math.max(1, Math.ceil(count / columns)) * cellHeight,
                3 * cellHeight
            )

            readonly property int columns:
                Math.max(1, Math.floor((width + 10) / 115))

            cellWidth: width / columns
            cellHeight: 112

            clip: true
            model: AppFilterModel

            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
                width: 6
            }

            function launchFirst() {
                if (count === 0)
                    return

                currentIndex = 0
                currentItem.launch()
            }

            delegate: AppTile {
                width: appGrid.cellWidth
                height: appGrid.cellHeight

                onLaunched: launcherRoot.closeRequested()
            }

            Text {
                anchors.centerIn: parent

                visible: appGrid.count === 0

                text: searchInput.text === ""
                    ? "Aucune application"
                    : "Aucun résultat"

                color: Theme.mutedTextColor
                font.pixelSize: 14
            }
        }

        // ========================================================
        // Session et Paramètres (maquette : .row)
        // ========================================================

        RowLayout {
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
                text: "Paramètres"

                onClicked: {
                    launcherRoot.closeRequested()
                    AppLauncher.openSettings("")
                }
            }
        }
    }
}
