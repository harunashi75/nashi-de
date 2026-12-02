import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: dockRoot

    height: Theme.dockHeight
    radius: Theme.dockRadius

    property int maximumWidth: 10000
    width: Math.min(maximumWidth, dockLayout.implicitWidth + 18)

    color: Theme.dockColor

    border.color: Theme.borderColor

    border.width: 1

    readonly property color nashiBorder:
        Theme.borderColor

    readonly property color nashiAccent:
        Theme.accentColor

    signal toggleLauncher()
    signal contextRequested(string desktopId, string name, real center)

    signal windowPickerRequested(
        var windows,
        string appName,
        string appIcon,
        string desktopId
    )

    Flickable {
        id: viewport

        anchors.fill: parent
        anchors.margins: 9
        contentWidth: dockLayout.implicitWidth
        contentHeight: height
        clip: contentWidth > width
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.HorizontalFlick

        RowLayout {
            id: dockLayout

            anchors.verticalCenter: parent.verticalCenter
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
                model: FavoritesManager.favorites.filter(id => id !== settings.desktopId)

                delegate: DockItem {
                    id: favoriteItem

                    required property string modelData

                    property var appData:
                        AppListModel.appByDesktopId(modelData)

                    property bool appRunning: false
                    property bool appActive: false
                    property bool allMinimized: false
                    property int appWindowCount: 0

                    function refreshWindowState() {
                        const windows =
                            TaskManager.windowsForApp(modelData)

                        appWindowCount = windows.length
                        appRunning = appWindowCount > 0
                        allMinimized = appRunning && windows.every(window => window.minimized)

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
                    isMinimized: allMinimized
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

                    onContextRequested: dockRoot.contextRequested(modelData, tooltipText,
                        mapToItem(dockRoot, width / 2, 0).x)

                    onClicked: {
                        const windows =
                            TaskManager.windowsForApp(modelData)

                        if (windows.length === 0) {
                            AppLauncher.launch(modelData)
                            return
                        }

                        if (windows.length === 1) {
                            if (windows[0].active)
                                TaskManager.minimizeWindow(windows[0].internalId)
                            else
                                TaskManager.restoreWindow(windows[0].internalId)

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
            // Nashi Settings (dernier bouton du dock de la maquette)
            // ========================================================

            DockItem {
                id: settings

                readonly property string desktopId: "org.nashi.Settings"
                readonly property var windows: {
                    const tasks = TaskManager.windows
                    return TaskManager.windowsForApp(desktopId)
                }

                iconSource: "qrc:/nashi/icons/org.nashi.Settings.svg"
                isRunning: windows.length > 0
                isActive: windows.some(window => window.active)
                isMinimized: isRunning && windows.every(window => window.minimized)
                windowCount: windows.length
                tooltipText: "Nashi Settings"

                accentColor: dockRoot.nashiAccent
                borderColor: dockRoot.nashiBorder

                onContextRequested: dockRoot.contextRequested(desktopId, tooltipText,
                    mapToItem(dockRoot, width / 2, 0).x)

                onClicked: {
                    if (windows.length === 0)
                        AppLauncher.openSettings("")
                    else if (windows.length > 1)
                        dockRoot.windowPickerRequested(windows, tooltipText, "", desktopId)
                    else if (isActive)
                        TaskManager.minimizeWindow(windows[0].internalId)
                    else
                        TaskManager.restoreWindow(windows[0].internalId)
                }
            }
        }
    }
}
