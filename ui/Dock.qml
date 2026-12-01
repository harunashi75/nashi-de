import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: dockRoot

    height: Theme.dockHeight
    radius: Theme.dockRadius

    width: dockLayout.implicitWidth + 18

    color: Theme.dockColor

    border.color: Theme.borderColor

    border.width: 1

    readonly property color nashiBorder:
        Theme.borderColor

    readonly property color nashiAccent:
        Theme.accentColor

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
        spacing: 8

        // ========================================================
        // Nashi Launcher
        // ========================================================

        DockItem {
            brand: true
            tooltipText: "Nashi DE — Lanceur"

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
        // Réglages Nashi (dernier bouton du dock de la maquette)
        // ========================================================

        DockItem {
            iconSource: "qrc:/nashi/icons/org.nashi.Settings.svg"
            tooltipText: "Réglages Nashi"

            accentColor: dockRoot.nashiAccent
            borderColor: dockRoot.nashiBorder

            onClicked: AppLauncher.openSettings("")
        }
    }
}
