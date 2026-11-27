import QtQuick
import QtQuick.Layouts

Rectangle {
    id: dockRoot

    readonly property var nashiRoot:
        Window.window

    height: 72
    radius: 32

    width: dockLayout.implicitWidth + 28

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

    signal windowPickerRequested(
        var windows,
        string appName,
        string appIcon,
        string desktopId
    )

    RowLayout {
        id: dockLayout

        anchors.centerIn: parent
        spacing: 10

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
            symbolIcon: "preferences-system-symbolic"
            tooltipText: "Réglages"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: {
                AppLauncher.launch("systemsettings")
            }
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