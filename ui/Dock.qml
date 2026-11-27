import QtQuick
import QtQuick.Layouts

Rectangle {
    id: dockRoot

    readonly property var nashiRoot:
        Window.window

    height: 74
    radius: 27

    width: dockLayout.implicitWidth + 24

    color: nashiRoot && nashiRoot.dockColor !== undefined
        ? nashiRoot.dockColor
        : Qt.rgba(0.11, 0.12, 0.14, 0.72)

    border.color: nashiRoot && nashiRoot.borderColor !== undefined
        ? nashiRoot.borderColor
        : Qt.rgba(1, 1, 1, 0.12)

    border.width: 1

    readonly property color nashiBorder:
        nashiRoot && nashiRoot.borderColor !== undefined
            ? nashiRoot.borderColor
            : Qt.rgba(1, 1, 1, 0.12)

    readonly property color nashiAccent:
        nashiRoot && nashiRoot.accentColor !== undefined
            ? nashiRoot.accentColor
            : "#007aff"

    signal toggleLauncher()

    // Abscisse (dans le dock) du bouton Contrôles, pour ancrer la bulle
    function controlCenterX() {
        return controlItem.mapToItem(dockRoot, controlItem.width / 2, 0).x
    }

    // Ouvre une bulle au-dessus du dock ("control" | "calc"),
    // centrée sur le bouton (abscisse dans le dock).
    signal popupRequested(string mode, real centerX)

    signal windowPickerRequested(
        var windows,
        string appName,
        string appIcon,
        string desktopId
    )

    RowLayout {
        id: dockLayout

        anchors.centerIn: parent
        spacing: 8

        // ========================================================
        // Nashi Launcher
        // ========================================================

        DockItem {
            brand: true
            tooltipText: "Lanceur Nashi"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: {
                dockRoot.toggleLauncher()
            }
        }

        // ========================================================
        // Favoris
        // ========================================================

        Repeater {
            model: FavoritesManager.favorites

            delegate: DockItem {
                id: favoriteItem

                required property string modelData

                property var appData:
                    AppListModel.appByDesktopId(modelData)

                property bool appRunning: false
                property bool appActive: false
                property int appWindowCount: 0

                function refreshWindowState() {
                    const windows =
                        TaskManager.windowsForApp(modelData)

                    appWindowCount = windows.length
                    appRunning = appWindowCount > 0

                    appActive =
                        TaskManager.isAppActive(modelData)
                }

                iconName:
                    appData.icon !== undefined
                        ? appData.icon
                        : ""

                fallbackText: "✨"

                tooltipText:
                    appData.name !== undefined
                        ? appData.name
                        : modelData

                isRunning: appRunning
                isActive: appActive
                windowCount: appWindowCount

                accentColor: dockRoot.nashiAccent
                borderColor: dockRoot.nashiBorder

                Component.onCompleted: {
                    refreshWindowState()
                }

                Connections {
                    target: TaskManager

                    function onWindowsChanged() {
                        favoriteItem.refreshWindowState()
                    }
                }

                onClicked: {
                    const windows =
                        TaskManager.windowsForApp(modelData)

                    if (windows.length === 0) {
                        AppLauncher.launch(modelData)
                        return
                    }

                    if (windows.length === 1) {
                        TaskManager.toggleWindow(
                            windows[0].internalId
                        )

                        return
                    }

                    dockRoot.windowPickerRequested(
                        windows,

                        appData.name !== undefined
                            ? appData.name
                            : modelData,

                        appData.icon !== undefined
                            ? appData.icon
                            : "",

                        modelData
                    )
                }
            }
        }

        // ========================================================
        // Recherche (la seule barre de recherche visible : comme la
        // maquette, elle vit dans le dock et ouvre le lanceur)
        // ========================================================

        Rectangle {
            id: searchPill

            Layout.preferredWidth: 200
            Layout.preferredHeight: 49

            radius: 17

            readonly property bool dark:
                dockRoot.nashiRoot
                && dockRoot.nashiRoot.darkMode === true

            color: searchMouse.containsMouse
                ? Qt.rgba(1, 1, 1, dark ? 0.16 : 0.85)
                : Qt.rgba(1, 1, 1, dark ? 0.08 : 0.55)

            border.color: dockRoot.nashiBorder
            border.width: 1

            Behavior on color {
                ColorAnimation {
                    duration: 140
                }
            }

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.verticalCenter: parent.verticalCenter

                spacing: 10

                NIcon {
                    anchors.verticalCenter: parent.verticalCenter

                    name: "system-search-symbolic"
                    tint: dockRoot.nashiRoot
                        && dockRoot.nashiRoot.mutedTextColor !== undefined
                        ? dockRoot.nashiRoot.mutedTextColor
                        : "#705e76"
                    size: 16
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter

                    text: "Rechercher dans Nashi"

                    color: dockRoot.nashiRoot
                        && dockRoot.nashiRoot.mutedTextColor !== undefined
                        ? dockRoot.nashiRoot.mutedTextColor
                        : "#705e76"
                    font.pixelSize: 12
                }
            }

            MouseArea {
                id: searchMouse

                anchors.fill: parent

                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: dockRoot.toggleLauncher()
            }
        }

        // ========================================================
        // Séparation
        // ========================================================

        Rectangle {
            Layout.preferredWidth: 2
            Layout.preferredHeight: 30

            radius: 1

            color: Qt.rgba(0.47, 0.33, 0.55, 0.16)
        }

        // ========================================================
        // Paramètres Nashi
        // ========================================================

        DockItem {
            iconName: "preferences-system"
            tooltipText: "Réglages"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: {
                AppLauncher.launch("systemsettings")
            }
        }

        // ========================================================
        // Calculatrice
        // ========================================================

        DockItem {
            id: calcItem

            iconName: "accessories-calculator"
            tooltipText: "Calculatrice"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: dockRoot.popupRequested(
                "calc",
                calcItem.mapToItem(dockRoot, calcItem.width / 2, 0).x
            )
        }

        // ========================================================
        // Espaces (vue d'ensemble KWin)
        // ========================================================

        DockItem {
            symbolIcon: "virtual-desktops-symbolic"
            tooltipText: "Espaces"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: AppLauncher.toggleOverview()
        }

        // ========================================================
        // Contrôles
        // ========================================================

        DockItem {
            id: controlItem

            symbolIcon: "view-media-equalizer-symbolic"
            tooltipText: "Contrôles"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: dockRoot.popupRequested(
                "control",
                controlItem.mapToItem(dockRoot, controlItem.width / 2, 0).x
            )
        }

        // ========================================================
        // Quitter Nashi
        // ========================================================

        DockItem {
            symbolIcon: "system-shutdown-symbolic"
            tooltipText: "Quitter Nashi"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: {
                Qt.quit()
            }
        }
    }
}