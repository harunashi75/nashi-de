import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: dockRoot

    readonly property bool vertical: ThemeManager.dockPosition !== "bottom"

    // Place disponible le long du bord ; le mode panneau la prend toute
    property int maximumLength: 10000
    readonly property int length: ThemeManager.dockExtend ? maximumLength
        : Math.min(maximumLength, (vertical ? dockLayout.implicitHeight : dockLayout.implicitWidth) + 18)

    width: vertical ? Theme.dockHeight : length
    height: vertical ? length : Theme.dockHeight
    radius: Theme.dockRadius

    // Réordonnancement des épinglées : rien n'est enregistré avant le
    // relâchement, les voisines s'écartent seulement à l'écran
    readonly property int pinnedCount:
        FavoritesManager.favorites.filter(id => id !== settings.desktopId).length
    readonly property real slot: Theme.dockButtonSize + 8
    property int dragFrom: -1
    property int dragTo: -1
    property real dragOffset: 0

    // Épinglées, puis les applications ouvertes qui ne le sont pas.
    // Une chaîne : le Repeater n'est reconstruit que si la liste change.
    readonly property string appIds: {
        const pinned = FavoritesManager.favorites.filter(id => id !== settings.desktopId)
        const ids = Array.from(pinned)
        if (ThemeManager.dockShowRunning) {
            const known = pinned.concat(settings.desktopId, ids).map(id => id.toLowerCase())
            for (const window of TaskManager.windows) {
                const names = [window.desktopFileName, window.resourceClass].filter(name => name !== "")
                if (names.length === 0 || names.some(name => known.includes(name.toLowerCase())))
                    continue
                known.push(names[0].toLowerCase())
                ids.push(names[0])
            }
        }
        return ids.join("\n")
    }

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

    // Centre d'un bouton le long du dock, pour placer son menu
    function itemCenter(item: Item): real {
        const point = item.mapToItem(dockRoot, item.width / 2, item.height / 2)
        return vertical ? point.y : point.x
    }

    Flickable {
        id: viewport

        anchors.fill: parent
        anchors.margins: 9
        contentWidth: dockRoot.vertical ? width : dockLayout.implicitWidth
        contentHeight: dockRoot.vertical ? dockLayout.implicitHeight : height
        clip: contentWidth > width || contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: dockRoot.vertical ? Flickable.VerticalFlick : Flickable.HorizontalFlick

        GridLayout {
            id: dockLayout

            x: Math.max(0, (viewport.width - implicitWidth) / 2)
            y: Math.max(0, (viewport.height - implicitHeight) / 2)
            columns: dockRoot.vertical ? 1 : 1000
            rowSpacing: 8
            columnSpacing: 8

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
                model: dockRoot.appIds === "" ? [] : dockRoot.appIds.split("\n")

                delegate: DockItem {
                    id: favoriteItem

                    required property string modelData
                    required property int index

                    // Décalage le long du dock pendant un réordonnancement
                    readonly property real shift: {
                        if (dockRoot.dragFrom < 0)
                            return 0
                        if (index === dockRoot.dragFrom)
                            return dockRoot.dragOffset
                        if (index > dockRoot.dragFrom && index <= dockRoot.dragTo)
                            return -dockRoot.slot
                        if (index < dockRoot.dragFrom && index >= dockRoot.dragTo)
                            return dockRoot.slot
                        return 0
                    }

                    movable: index < dockRoot.pinnedCount
                    z: dragging ? 1 : 0

                    transform: Translate {
                        x: dockRoot.vertical ? 0 : favoriteItem.shift
                        y: dockRoot.vertical ? favoriteItem.shift : 0
                    }

                    onDragMoved: (offset) => {
                        const along = dockRoot.vertical ? offset.y : offset.x
                        dockRoot.dragOffset = Math.max(-index * dockRoot.slot,
                            Math.min((dockRoot.pinnedCount - 1 - index) * dockRoot.slot, along))
                        dockRoot.dragTo = index + Math.round(dockRoot.dragOffset / dockRoot.slot)
                        dockRoot.dragFrom = index
                    }

                    onDragFinished: (accepted) => {
                        const ids = dockRoot.appIds.split("\n")
                        const from = dockRoot.dragFrom
                        const to = dockRoot.dragTo
                        dockRoot.dragFrom = dockRoot.dragTo = -1
                        // En dernier : la liste change et détruit ce bouton
                        if (accepted && from >= 0 && from !== to)
                            FavoritesManager.moveFavorite(ids[from], ids[to])
                    }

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
                        dockRoot.itemCenter(favoriteItem))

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
                    dockRoot.itemCenter(settings))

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
