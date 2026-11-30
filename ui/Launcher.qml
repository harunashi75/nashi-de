import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Nashi Library : la feuille d'applications de la maquette v10
// (grand verre arrondi, titre à gauche, recherche à droite, tuiles
// « icône / nom / catégorie »).
Rectangle {
    id: launcherRoot

    radius: 38
    z: 99
    visible: false

    color: Theme.strongGlassColor

    border.color: Theme.borderColor
    border.width: 1

    // ============================================================
    // Ouverture / fermeture
    // ============================================================

    function toggle() {
        launcherRoot.visible = !launcherRoot.visible

        if (launcherRoot.visible)
            prepare()
    }

    function prepare() {
        searchInput.text = ""
        AppFilterModel.searchText = ""
        searchInput.forceActiveFocus()
        openAnimation.restart()
    }

    function close() {
        launcherRoot.visible = false
    }

    transform: [
        Translate {
            id: launcherTranslate
            y: 0
        },

        Scale {
            id: launcherScale

            origin.x: launcherRoot.width / 2
            origin.y: launcherRoot.height / 2

            xScale: 1
            yScale: 1
        }
    ]

    ParallelAnimation {
        id: openAnimation

        NumberAnimation {
            target: launcherRoot
            property: "opacity"
            from: 0
            to: 1
            duration: 220 * Theme.motionScale
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherTranslate
            property: "y"
            from: 14
            to: 0
            duration: 260 * Theme.motionScale
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherScale
            property: "xScale"
            from: 0.97
            to: 1
            duration: 260 * Theme.motionScale
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherScale
            property: "yScale"
            from: 0.97
            to: 1
            duration: 260 * Theme.motionScale
            easing.type: Easing.OutCubic
        }
    }

    // Les clics sur la feuille ne doivent pas fermer la Library
    MouseArea {
        anchors.fill: parent
    }

    // ============================================================
    // Contenu
    // ============================================================

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28

        spacing: 20

        // ========================================================
        // En-tête : titre à gauche, recherche à droite
        // ========================================================

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            // Tuile de marque
            Rectangle {
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48

                radius: 17

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: Theme.accentSecondaryColor
                    }

                    GradientStop {
                        position: 1
                        color: Theme.accentColor
                    }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    radius: 7
                    color: Qt.rgba(1, 1, 1, 0.92)
                }
            }

            ColumnLayout {
                spacing: 2

                Text {
                    text: "Nashi Library"

                    color: Theme.textColor

                    font.family: Theme.serifFamily
                    font.pixelSize: 28
                    font.letterSpacing: -0.6
                }

                Text {
                    text: "Toutes vos apps, un seul espace."

                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }
            }

            Item {
                Layout.fillWidth: true
            }

            // Recherche
            Rectangle {
                Layout.preferredWidth: 300
                Layout.preferredHeight: 44

                radius: 16

                color: Theme.darkMode
                    ? Qt.rgba(1, 1, 1, searchInput.activeFocus ? 0.12 : 0.07)
                    : Qt.rgba(1, 1, 1, searchInput.activeFocus ? 0.98 : 0.7)

                border.width: searchInput.activeFocus ? 2 : 1
                border.color: searchInput.activeFocus
                    ? Theme.accentColor
                    : Theme.hairlineColor

                Behavior on color {
                    ColorAnimation {
                        duration: 130 * Theme.motionScale
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 12

                    spacing: 10

                    NIcon {
                        name: "system-search-symbolic"
                        tint: Theme.mutedTextColor
                        size: 17
                    }

                    TextField {
                        id: searchInput

                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        placeholderText: "Rechercher une app…"
                        placeholderTextColor: Theme.mutedTextColor

                        color: Theme.textColor
                        font.pixelSize: 14

                        background: null
                        selectByMouse: true

                        onTextChanged: {
                            AppFilterModel.searchText = text
                        }

                        Keys.onEscapePressed: launcherRoot.close()
                    }

                    Text {
                        text: "Échap"

                        color: Theme.subtleTextColor
                        font.pixelSize: 10
                    }
                }
            }
        }

        // ========================================================
        // Grille d'applications
        // ========================================================

        GridView {
            id: appGrid

            Layout.fillWidth: true
            Layout.fillHeight: true

            // Colonnes adaptatives (comme minmax(115px, 1fr))
            readonly property int columns:
                Math.max(3, Math.floor(width / 128))

            cellWidth: Math.floor(width / columns)
            cellHeight: 138

            clip: true
            model: AppFilterModel

            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
                width: 6
            }

            delegate: AppTile {
                width: appGrid.cellWidth
                height: appGrid.cellHeight

                onLaunched: launcherRoot.close()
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
        // Pied : aide
        // ========================================================

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true

                text: appGrid.count + (
                    appGrid.count === 1
                        ? " application"
                        : " applications"
                )

                color: Theme.subtleTextColor
                font.pixelSize: 11
            }

            Text {
                text: "Clic droit pour épingler une application"

                color: Theme.subtleTextColor
                font.pixelSize: 11
            }
        }
    }
}
