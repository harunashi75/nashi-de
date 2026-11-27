import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Nashi Library : la feuille d'applications de la maquette v10
// (grand verre arrondi, titre à gauche, recherche à droite, tuiles
// « icône / nom / catégorie »).
Rectangle {
    id: launcherRoot

    radius: 38
    z: 99
    visible: false

    // ============================================================
    // Palette Nashi (relayée par LauncherWindow)
    // ============================================================

    readonly property var nashiRoot: Window.window

    readonly property bool dark:
        nashiRoot && nashiRoot.darkMode === true

    readonly property color nashiText:
        nashiRoot && nashiRoot.textColor !== undefined
            ? nashiRoot.textColor
            : "#33253c"

    readonly property color nashiMuted:
        nashiRoot && nashiRoot.mutedTextColor !== undefined
            ? nashiRoot.mutedTextColor
            : "#705e76"

    readonly property color nashiSubtle:
        nashiRoot && nashiRoot.subtleTextColor !== undefined
            ? nashiRoot.subtleTextColor
            : "#9a8aa3"

    readonly property color nashiGlass:
        nashiRoot && nashiRoot.strongGlassColor !== undefined
            ? nashiRoot.strongGlassColor
            : Qt.rgba(1, 0.99, 1, 0.94)

    readonly property color nashiBorder:
        nashiRoot && nashiRoot.borderColor !== undefined
            ? nashiRoot.borderColor
            : Qt.rgba(1, 1, 1, 0.9)

    readonly property color nashiHairline:
        nashiRoot && nashiRoot.hairlineColor !== undefined
            ? nashiRoot.hairlineColor
            : Qt.rgba(0.47, 0.33, 0.55, 0.14)

    readonly property color nashiAccent:
        nashiRoot && nashiRoot.accentColor !== undefined
            ? nashiRoot.accentColor
            : "#d66fa2"

    readonly property color nashiAccentSecondary:
        nashiRoot && nashiRoot.accentSecondaryColor !== undefined
            ? nashiRoot.accentSecondaryColor
            : "#f6b9d1"

    readonly property string serifFamily:
        nashiRoot && nashiRoot.serifFamily !== undefined
            ? nashiRoot.serifFamily
            : "serif"

    color: nashiGlass

    border.color: nashiBorder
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
            duration: 220
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherTranslate
            property: "y"
            from: 14
            to: 0
            duration: 260
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherScale
            property: "xScale"
            from: 0.97
            to: 1
            duration: 260
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherScale
            property: "yScale"
            from: 0.97
            to: 1
            duration: 260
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
                        color: launcherRoot.nashiAccentSecondary
                    }

                    GradientStop {
                        position: 1
                        color: launcherRoot.nashiAccent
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

                    color: launcherRoot.nashiText

                    font.family: launcherRoot.serifFamily
                    font.pixelSize: 28
                    font.letterSpacing: -0.6
                }

                Text {
                    text: "Toutes vos apps, un seul espace."

                    color: launcherRoot.nashiMuted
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

                color: launcherRoot.dark
                    ? Qt.rgba(1, 1, 1, searchInput.activeFocus ? 0.12 : 0.07)
                    : Qt.rgba(1, 1, 1, searchInput.activeFocus ? 0.98 : 0.7)

                border.width: searchInput.activeFocus ? 2 : 1
                border.color: searchInput.activeFocus
                    ? launcherRoot.nashiAccent
                    : launcherRoot.nashiHairline

                Behavior on color {
                    ColorAnimation {
                        duration: 130
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 12

                    spacing: 10

                    NIcon {
                        name: "system-search-symbolic"
                        tint: launcherRoot.nashiMuted
                        size: 17
                    }

                    TextField {
                        id: searchInput

                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        placeholderText: "Rechercher une app…"
                        placeholderTextColor: launcherRoot.nashiMuted

                        color: launcherRoot.nashiText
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

                        color: launcherRoot.nashiSubtle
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

            delegate: Item {
                id: delegateItem

                width: appGrid.cellWidth
                height: appGrid.cellHeight

                property bool favorite:
                    FavoritesManager.isFavorite(desktopId)

                Connections {
                    target: FavoritesManager

                    function onFavoritesChanged() {
                        delegateItem.favorite =
                            FavoritesManager.isFavorite(desktopId)
                    }
                }

                Rectangle {
                    id: tile

                    anchors.fill: parent
                    anchors.margins: 8

                    radius: 24

                    // Carte légèrement teintée d'accent (maquette :
                    // gradient(accent-softer, card-bg)), plus claire
                    // et soulevée au survol.
                    color: launcherRoot.dark
                        ? Qt.rgba(1, 1, 1, gridMouse.containsMouse ? 0.13 : 0.06)
                        : Qt.rgba(1, 1, 1, gridMouse.containsMouse ? 0.98 : 0.62)

                    border.width: 1
                    border.color: gridMouse.containsMouse
                        ? Qt.rgba(
                            launcherRoot.nashiAccent.r,
                            launcherRoot.nashiAccent.g,
                            launcherRoot.nashiAccent.b,
                            0.35)
                        : launcherRoot.nashiHairline

                    transform: Translate {
                        y: gridMouse.containsMouse ? -5 : 0

                        Behavior on y {
                            NumberAnimation {
                                duration: 180
                                easing.type: Easing.OutCubic
                            }
                        }
                    }

                    Behavior on color {
                        ColorAnimation {
                            duration: 140
                        }
                    }

                    ColumnLayout {
                        anchors.centerIn: parent
                        width: parent.width - 12

                        spacing: 4

                        Item {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 56
                            Layout.preferredHeight: 56

                            Button {
                                anchors.centerIn: parent

                                width: 52
                                height: 52

                                icon.name:
                                    appIcon.startsWith("/")
                                        ? ""
                                        : appIcon

                                icon.source:
                                    appIcon.startsWith("/")
                                        ? "file://" + appIcon
                                        : ""

                                icon.width: 46
                                icon.height: 46
                                icon.color: "transparent"

                                background: null
                                enabled: false
                            }

                            // Favori
                            Rectangle {
                                visible: delegateItem.favorite

                                anchors.top: parent.top
                                anchors.right: parent.right
                                anchors.topMargin: -2
                                anchors.rightMargin: -6

                                width: 18
                                height: 18
                                radius: 9

                                color: launcherRoot.nashiAccent

                                border.width: 2
                                border.color: launcherRoot.nashiGlass

                                Text {
                                    anchors.centerIn: parent

                                    text: "★"
                                    color: "white"
                                    font.pixelSize: 10
                                }
                            }
                        }

                        Text {
                            Layout.fillWidth: true

                            text: appName

                            color: launcherRoot.nashiText
                            font.pixelSize: 12
                            font.weight: Font.DemiBold

                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter
                        }

                        Text {
                            Layout.fillWidth: true

                            text: appCategory

                            color: launcherRoot.nashiMuted
                            font.pixelSize: 10

                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                }

                MouseArea {
                    id: gridMouse

                    anchors.fill: parent

                    hoverEnabled: true

                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: Qt.PointingHandCursor

                    onClicked: function(mouse) {
                        if (mouse.button === Qt.RightButton) {
                            FavoritesManager.toggleFavorite(desktopId)
                            return
                        }

                        AppLauncher.launch(desktopId)
                        launcherRoot.close()
                    }
                }
            }

            Text {
                anchors.centerIn: parent

                visible: appGrid.count === 0

                text: searchInput.text === ""
                    ? "Aucune application"
                    : "Aucun résultat"

                color: launcherRoot.nashiMuted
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

                color: launcherRoot.nashiSubtle
                font.pixelSize: 11
            }

            Text {
                text: "Clic droit pour épingler une application"

                color: launcherRoot.nashiSubtle
                font.pixelSize: 11
            }
        }
    }
}
