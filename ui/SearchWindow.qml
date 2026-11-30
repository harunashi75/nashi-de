pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Recherche du dock (maquette : #dock-search + #search-pop).
//
// Le dock n'a pas le clavier (layer-shell sans interactivité) : un
// clic sur sa pastille ouvre ce calque plein écran, qui prend le
// clavier et pose un champ de saisie élargi exactement sur la
// pastille. Les apps trouvées s'affichent dans une bulle au-dessus.
// Haut / Bas : choisir, Entrée : ouvrir, Échap ou clic dehors : fermer.
Window {
    id: searchWindow

    // Centre de la pastille du dock, en coordonnées écran
    property real anchorX: 0
    property real anchorCenterY: 0

    // Distance entre le bas de l'écran et le bas de la bulle
    property int bottomOffset: 108

    property bool opened: false

    signal libraryRequested()

    function openAt(x, centerY) {
        if (opened) {
            close()
            return
        }

        anchorX = x
        anchorCenterY = centerY

        searchInput.text = ""
        AppSearchModel.searchText = ""
        results.currentIndex = 0

        opened = true
        searchInput.forceActiveFocus()
    }

    function close() {
        opened = false
        searchInput.focus = false
    }

    function launchCurrent() {
        if (results.currentItem === null)
            return

        AppLauncher.launch(results.currentItem.desktopId)
        close()
    }

    visible: opened
    title: "Nashi Search"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-search"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityExclusive

    // Clic en dehors : ferme
    MouseArea {
        anchors.fill: parent

        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: searchWindow.close()
    }

    // ============================================================
    // Bulle de résultats
    // ============================================================

    Rectangle {
        id: bubble

        readonly property int rowHeight: 58
        readonly property int maxRows: 6

        width: 430
        height: column.implicitHeight + 24

        x: Math.max(
            12,
            Math.min(
                searchWindow.width - width - 12,
                searchWindow.anchorX - width / 2
            )
        )
        y: searchWindow.height - searchWindow.bottomOffset - height

        radius: 24

        color: Theme.controlColor
        border.color: Theme.borderColor
        border.width: 1

        opacity: searchWindow.opened ? 1 : 0
        transform: Translate {
            y: searchWindow.opened ? 0 : 12

            Behavior on y {
                NumberAnimation {
                    duration: 200 * Theme.motionScale
                    easing.type: Easing.OutCubic
                }
            }
        }

        Behavior on opacity {
            NumberAnimation {
                duration: 200 * Theme.motionScale
            }
        }

        // Les clics dans la bulle ne ferment pas
        MouseArea {
            anchors.fill: parent
        }

        Column {
            id: column

            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: 12
            }

            spacing: 6

            Text {
                leftPadding: 8

                text: searchInput.text.trim() === ""
                    ? "Apps les plus utilisées"
                    : "Applications"

                color: Theme.subtleTextColor
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }

            ListView {
                id: results

                width: parent.width
                height: Math.min(count, bubble.maxRows) * bubble.rowHeight

                clip: true
                model: AppSearchModel
                currentIndex: 0
                boundsBehavior: Flickable.StopAtBounds
                highlightMoveDuration: 0

                delegate: Rectangle {
                    id: row

                    required property int index
                    required property string desktopId
                    required property string appName
                    required property string appIcon
                    required property string appCategory

                    width: results.width
                    height: bubble.rowHeight

                    radius: 15

                    readonly property bool current:
                        ListView.isCurrentItem

                    color: current
                        ? Theme.panelCardHoverColor
                        : "transparent"

                    Behavior on color {
                        ColorAnimation {
                            duration: 120 * Theme.motionScale
                        }
                    }

                    Row {
                        anchors.left: parent.left
                        anchors.leftMargin: 11
                        anchors.verticalCenter: parent.verticalCenter

                        spacing: 12

                        // Icône : nom de thème ou chemin absolu
                        Button {
                            anchors.verticalCenter: parent.verticalCenter

                            width: 34
                            height: 34

                            icon.name: row.appIcon.startsWith("/")
                                ? "" : row.appIcon
                            icon.source: row.appIcon.startsWith("/")
                                ? "file://" + row.appIcon : ""
                            icon.width: 32
                            icon.height: 32
                            icon.color: "transparent"

                            background: null
                            enabled: false
                        }

                        Column {
                            anchors.verticalCenter: parent.verticalCenter

                            width: row.width - 34 - 12 - 22

                            Text {
                                width: parent.width

                                text: row.appName
                                color: Theme.textColor
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }

                            Text {
                                width: parent.width
                                visible: text !== ""

                                text: row.appCategory
                                color: Theme.mutedTextColor
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent

                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onEntered: results.currentIndex = row.index
                        onClicked: {
                            results.currentIndex = row.index
                            searchWindow.launchCurrent()
                        }
                    }
                }
            }

            Text {
                visible: results.count === 0

                width: parent.width
                topPadding: 14
                bottomPadding: 14

                text: "Aucune app pour « " + searchInput.text.trim() + " »"

                color: Theme.mutedTextColor
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideMiddle
            }

            // Pied : aide clavier + accès à la Library
            Item {
                width: parent.width
                height: 30

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter

                    text: "↑↓ choisir · Entrée ouvrir · Échap fermer"
                    color: Theme.subtleTextColor
                    font.pixelSize: 10
                }

                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter

                    text: "Toute la Library →"
                    color: libraryMouse.containsMouse
                        ? Theme.accentColor
                        : Theme.mutedTextColor
                    font.pixelSize: 11
                    font.weight: Font.DemiBold

                    MouseArea {
                        id: libraryMouse

                        anchors.fill: parent
                        anchors.margins: -6

                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            searchWindow.close()
                            searchWindow.libraryRequested()
                        }
                    }
                }
            }
        }
    }

    // ============================================================
    // Champ de saisie, posé sur la pastille du dock (élargi comme
    // #dock-search:focus-within dans la maquette)
    // ============================================================

    Rectangle {
        id: field

        width: searchWindow.opened ? 270 : 200
        height: 48

        x: Math.max(
            12,
            Math.min(
                searchWindow.width - width - 12,
                searchWindow.anchorX - width / 2
            )
        )
        y: searchWindow.anchorCenterY - height / 2

        radius: 17

        color: Theme.darkMode
            ? Qt.lighter(Theme.dockColor, 1.25)
            : Qt.rgba(1, 1, 1, 0.96)

        border.width: 2
        border.color: Theme.accentColor

        Behavior on width {
            NumberAnimation {
                duration: 280 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: searchInput.forceActiveFocus()
        }

        NIcon {
            id: searchIcon

            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter

            name: "system-search-symbolic"
            tint: Theme.accentColor
            size: 16
        }

        TextField {
            id: searchInput

            anchors {
                left: searchIcon.right
                leftMargin: 6
                right: parent.right
                rightMargin: 10
                verticalCenter: parent.verticalCenter
            }

            placeholderText: "Rechercher dans Nashi…"
            placeholderTextColor: Theme.mutedTextColor

            color: Theme.textColor
            font.pixelSize: 13

            background: null

            onTextChanged: {
                AppSearchModel.searchText = text.trim()
                results.currentIndex = 0
            }

            Keys.onEscapePressed: searchWindow.close()
            Keys.onReturnPressed: searchWindow.launchCurrent()
            Keys.onEnterPressed: searchWindow.launchCurrent()

            Keys.onDownPressed: {
                if (results.currentIndex < results.count - 1)
                    results.currentIndex++
            }

            Keys.onUpPressed: {
                if (results.currentIndex > 0)
                    results.currentIndex--
            }
        }
    }
}
