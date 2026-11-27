import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: launcherRoot

    width: 620
    height: 440

    radius: 19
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
        anchors.margins: 12

        spacing: 8

        // ========================================================
        // Recherche
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 46

            radius: 12

            color: Qt.rgba(
                0.5,
                0.5,
                0.5,
                searchInput.activeFocus
                    ? 0.13
                    : 0.09
            )

            border.color:
                searchInput.activeFocus
                    ? Qt.rgba(
                        novaAccent.r,
                        novaAccent.g,
                        novaAccent.b,
                        0.40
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

                anchors.leftMargin: 14
                anchors.rightMargin: 12

                spacing: 9

                Text {
                    text: "🔎"
                    font.pixelSize: 17
                }

                TextField {
                    id: searchInput

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    placeholderText:
                        "Search applications…"

                    placeholderTextColor:
                        launcherRoot.novaMuted

                    color:
                        launcherRoot.novaText

                    font.pixelSize: 14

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
                        escapeText.implicitWidth + 12

                    implicitHeight: 22

                    radius: 6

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

                        font.pixelSize: 9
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
                        : "Search results"

                color:
                    launcherRoot.novaMuted

                font.pixelSize: 11
                font.bold: true
            }

            Text {
                text:
                    appGrid.count + (
                        appGrid.count === 1
                            ? " app"
                            : " apps"
                    )

                color:
                    launcherRoot.novaSubtle

                font.pixelSize: 9
            }
        }

        // ========================================================
        // Applications
        // ========================================================

        GridView {
            id: appGrid

            Layout.fillWidth: true
            Layout.fillHeight: true

            cellWidth: 99
            cellHeight: 94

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

                    radius: 11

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

                            width: 52
                            height: 52

                            radius: 14

                            color:
                                gridMouse.containsMouse
                                    ? Qt.rgba(
                                        0.5,
                                        0.5,
                                        0.5,
                                        0.13
                                    )
                                    : Qt.rgba(
                                        0.5,
                                        0.5,
                                        0.5,
                                        0.07
                                    )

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
                                width: 19
                                height: 19

                                radius: 10

                                anchors.top:
                                    parent.top

                                anchors.right:
                                    parent.right

                                anchors.topMargin: -4
                                anchors.rightMargin: -4

                                visible:
                                    delegateItem.favorite

                                color:
                                    launcherRoot.novaGlass

                                border.color:
                                    launcherRoot.novaBorder

                                border.width: 1

                                Text {
                                    anchors.centerIn:
                                        parent

                                    text: "⭐"

                                    font.pixelSize: 11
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

                            font.pixelSize: 11
                            font.bold:
                                gridMouse.containsMouse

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
                        ? "✨ No applications"
                        : "🔎 No results"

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

                text:
                    "✨ Nova"

                color:
                    launcherRoot.novaSubtle

                font.pixelSize: 9
            }

            Text {
                text:
                    "Right click ⭐ Favorite"

                color:
                    launcherRoot.novaSubtle

                font.pixelSize: 9
            }
        }
    }
}