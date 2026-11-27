import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: launcherRoot

    width: 620
    height: 440

    radius: 32
    z: 99
    visible: false

    // ============================================================
    // Palette Nova
    // ============================================================

    readonly property var novaRoot:
        Window.window

    readonly property color novaText:
        novaRoot && novaRoot.textColor !== undefined
            ? novaRoot.textColor
            : "#f5f7fa"

    readonly property color novaMuted:
        novaRoot && novaRoot.mutedTextColor !== undefined
            ? novaRoot.mutedTextColor
            : "#aab2bf"

    readonly property color novaSubtle:
        novaRoot && novaRoot.subtleTextColor !== undefined
            ? novaRoot.subtleTextColor
            : "#858e9c"

    readonly property color novaGlass:
        novaRoot && novaRoot.strongGlassColor !== undefined
            ? novaRoot.strongGlassColor
            : Qt.rgba(0.12, 0.13, 0.15, 0.90)

    readonly property color novaBorder:
        novaRoot && novaRoot.borderColor !== undefined
            ? novaRoot.borderColor
            : Qt.rgba(1, 1, 1, 0.12)

    readonly property color novaHairline:
        novaRoot && novaRoot.hairlineColor !== undefined
            ? novaRoot.hairlineColor
            : Qt.rgba(1, 1, 1, 0.08)

    readonly property color novaAccent:
        novaRoot && novaRoot.accentColor !== undefined
            ? novaRoot.accentColor
            : "#007aff"

    readonly property bool dark:
        novaRoot && novaRoot.darkMode === true

    color: novaGlass

    border.color: novaBorder
    border.width: 1

    // ============================================================
    // Ouverture / fermeture
    // ============================================================

    function toggle() {
        launcherRoot.visible =
            !launcherRoot.visible

        if (launcherRoot.visible) {
            searchInput.text = ""

            AppFilterModel.searchText = ""

            searchInput.forceActiveFocus()

            openAnimation.restart()
        }
    }

    function close() {
        launcherRoot.visible = false
    }

    // ============================================================
    // Animation d'ouverture
    // ============================================================

    transform: [
        Translate {
            id: launcherTranslate
            y: 0
        },

        Scale {
            id: launcherScale

            origin.x: launcherRoot.width / 2
            origin.y: 0

            xScale: 1
            yScale: 1
        }
    ]

    opacity: 1

    ParallelAnimation {
        id: openAnimation

        NumberAnimation {
            target: launcherRoot
            property: "opacity"

            from: 0
            to: 1

            duration: 160
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherTranslate
            property: "y"

            from: -8
            to: 0

            duration: 160
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherScale
            property: "xScale"

            from: 0.98
            to: 1

            duration: 160
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: launcherScale
            property: "yScale"

            from: 0.98
            to: 1

            duration: 160
            easing.type: Easing.OutCubic
        }
    }

    // ============================================================
    // Contenu
    // ============================================================

    ColumnLayout {
        id: contentColumn

        anchors.fill: parent
        anchors.margins: 16

        spacing: 10

        // ========================================================
        // Recherche
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 50

            radius: height / 2

            color: launcherRoot.dark
                ? Qt.rgba(1, 1, 1, searchInput.activeFocus ? 0.11 : 0.07)
                : Qt.rgba(1, 1, 1, searchInput.activeFocus ? 0.95 : 0.65)

            border.color:
                searchInput.activeFocus
                    ? Qt.rgba(
                        novaAccent.r,
                        novaAccent.g,
                        novaAccent.b,
                        0.55
                    )
                    : novaHairline

            border.width: 1

            Behavior on color {
                ColorAnimation {
                    duration: 130
                }
            }

            RowLayout {
                anchors.fill: parent

                anchors.leftMargin: 18
                anchors.rightMargin: 14

                spacing: 10

                NIcon {
                    name: "system-search-symbolic"
                    tint: launcherRoot.novaMuted
                    size: 18
                }

                TextField {
                    id: searchInput

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    placeholderText:
                        "Rechercher une application…"

                    placeholderTextColor:
                        launcherRoot.novaMuted

                    color:
                        launcherRoot.novaText

                    font.pixelSize: 15

                    background: null

                    selectByMouse: true

                    onTextChanged: {
                        AppFilterModel.searchText =
                            text
                    }

                    Keys.onEscapePressed: {
                        launcherRoot.close()
                    }
                }

                Rectangle {
                    implicitWidth:
                        escapeText.implicitWidth + 16

                    implicitHeight: 24

                    radius: height / 2

                    color:
                        Qt.rgba(
                            0.5,
                            0.5,
                            0.5,
                            0.07
                        )

                    border.color:
                        launcherRoot.novaHairline

                    border.width: 1

                    Text {
                        id: escapeText

                        anchors.centerIn: parent

                        text: "Esc"

                        color:
                            launcherRoot.novaSubtle

                        font.pixelSize: 10
                    }
                }
            }
        }

        // ========================================================
        // Titre
        // ========================================================

        RowLayout {
            Layout.fillWidth: true

            Layout.leftMargin: 4
            Layout.rightMargin: 4

            Text {
                Layout.fillWidth: true

                text:
                    searchInput.text === ""
                        ? "Applications"
                        : "Résultats"

                color:
                    launcherRoot.novaMuted

                font.pixelSize: 12
                font.weight: Font.DemiBold
            }

            Text {
                text:
                    appGrid.count + (
                        appGrid.count === 1
                            ? " application"
                            : " applications"
                    )

                color:
                    launcherRoot.novaSubtle

                font.pixelSize: 11
            }
        }

        // ========================================================
        // Applications
        // ========================================================

        GridView {
            id: appGrid

            Layout.fillWidth: true
            Layout.fillHeight: true

            cellWidth: 98
            cellHeight: 100

            clip: true

            model: AppFilterModel

            boundsBehavior:
                Flickable.StopAtBounds

            delegate: Item {
                id: delegateItem

                width: appGrid.cellWidth
                height: appGrid.cellHeight

                property bool favorite:
                    FavoritesManager.isFavorite(
                        desktopId
                    )

                Connections {
                    target: FavoritesManager

                    function onFavoritesChanged() {
                        delegateItem.favorite =
                            FavoritesManager.isFavorite(
                                desktopId
                            )
                    }
                }

                Rectangle {
                    id: appBackground

                    anchors.fill: parent
                    anchors.margins: 3

                    radius: 22

                    color:
                        gridMouse.containsMouse
                            ? Qt.rgba(
                                novaAccent.r,
                                novaAccent.g,
                                novaAccent.b,
                                0.13
                            )
                            : "transparent"

                    Behavior on color {
                        ColorAnimation {
                            duration: 120
                        }
                    }

                    ColumnLayout {
                        anchors.centerIn: parent

                        spacing: 7

                        // ==========================================
                        // Icône
                        // ==========================================

                        Rectangle {
                            Layout.alignment:
                                Qt.AlignHCenter

                            width: 56
                            height: 56

                            radius: 19

                            color: launcherRoot.dark
                                ? Qt.rgba(1, 1, 1,
                                    gridMouse.containsMouse ? 0.14 : 0.08)
                                : Qt.rgba(1, 1, 1,
                                    gridMouse.containsMouse ? 0.95 : 0.70)

                            border.color:
                                launcherRoot.novaHairline

                            border.width: 1

                            scale:
                                gridMouse.containsMouse
                                    ? 1.06
                                    : 1.0

                            Behavior on scale {
                                NumberAnimation {
                                    duration: 140
                                    easing.type:
                                        Easing.OutCubic
                                }
                            }

                            Button {
                                anchors.centerIn:
                                    parent

                                width: 34
                                height: 34

                                icon.name:
                                    appIcon.startsWith("/")
                                        ? ""
                                        : appIcon

                                icon.source:
                                    appIcon.startsWith("/")
                                        ? "file://" + appIcon
                                        : ""

                                icon.width: 32
                                icon.height: 32

                                icon.color:
                                    "transparent"

                                background: null
                                enabled: false
                            }

                            // ⭐ Favori :
                            // emoji volontairement conservé.
                            Rectangle {
                                width: 18
                                height: 18

                                radius: 9

                                anchors.top:
                                    parent.top

                                anchors.right:
                                    parent.right

                                anchors.topMargin: -4
                                anchors.rightMargin: -4

                                visible:
                                    delegateItem.favorite

                                color:
                                    launcherRoot.novaAccent

                                border.color:
                                    launcherRoot.novaGlass

                                border.width: 2

                                Text {
                                    anchors.centerIn:
                                        parent

                                    text: "★"
                                    color: "white"

                                    font.pixelSize: 10
                                }
                            }
                        }

                        // ==========================================
                        // Nom
                        // ==========================================

                        Text {
                            Layout.maximumWidth: 88

                            Layout.alignment:
                                Qt.AlignHCenter

                            text: appName

                            color:
                                launcherRoot.novaText

                            font.pixelSize: 12
                            font.weight:
                                gridMouse.containsMouse
                                    ? Font.DemiBold
                                    : Font.Normal

                            elide:
                                Text.ElideRight

                            horizontalAlignment:
                                Text.AlignHCenter
                        }
                    }
                }

                MouseArea {
                    id: gridMouse

                    anchors.fill: parent

                    hoverEnabled: true

                    acceptedButtons:
                        Qt.LeftButton
                        | Qt.RightButton

                    cursorShape:
                        Qt.PointingHandCursor

                    onClicked: function(mouse) {
                        if (
                            mouse.button
                            === Qt.RightButton
                        ) {
                            FavoritesManager
                                .toggleFavorite(
                                    desktopId
                                )

                            return
                        }

                        AppLauncher.launch(
                            desktopId
                        )

                        launcherRoot.close()
                    }
                }
            }

            // ====================================================
            // Aucun résultat
            // ====================================================

            Text {
                anchors.centerIn: parent

                visible:
                    appGrid.count === 0

                text:
                    searchInput.text === ""
                        ? "Aucune application"
                        : "Aucun résultat"

                color:
                    launcherRoot.novaMuted

                font.pixelSize: 13
            }
        }

        // ========================================================
        // Footer
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1

            color:
                launcherRoot.novaHairline
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 24

            Text {
                Layout.fillWidth: true

                text: "Nashi"

                color: launcherRoot.novaMuted

                font.family: launcherRoot.novaRoot
                    && launcherRoot.novaRoot.serifFamily !== undefined
                    ? launcherRoot.novaRoot.serifFamily
                    : "serif"
                font.pixelSize: 13
            }

            Text {
                text: "Clic droit pour épingler une application"

                color:
                    launcherRoot.novaSubtle

                font.pixelSize: 11
            }
        }
    }
}