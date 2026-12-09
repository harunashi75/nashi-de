import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

Window {
    id: statusWindow

    property string page: ""
    readonly property bool open: page !== ""
    property int topOffset: 76
    property int bottomOffset: 90
    // Distance au bord quand le dock est à gauche ou à droite
    readonly property int dockSideOffset: Theme.desktopSideInset + Theme.dockHeight + 8
    property var dockApp: ({ id: "", name: "", center: 0 })

    // Depuis Pulse
    signal notificationsRequested()
    signal sessionRequested()

    function openDockMenu(app) {
        dockApp = app
        page = "dock"
        dismiss.forceActiveFocus()
    }

    function toggle(page) {
        statusWindow.page = statusWindow.page === page ? "" : page
        if (open) {
            dismiss.forceActiveFocus()
            if (statusWindow.page === "session")
                PowerControl.refreshCapabilities()
        }
    }

    function close() {
        page = ""
    }

    visible: open
    title: "Nashi Panels"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-status"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityExclusive

    Item {
        id: dismiss

        anchors.fill: parent
        Keys.onEscapePressed: statusWindow.close()

        MouseArea {
            anchors.fill: parent
            onClicked: statusWindow.close()
        }

        Loader {
            x: statusWindow.page === "quick" ? 0
                : statusWindow.page === "overview" ? sideInset
                : statusWindow.page === "calendar" ? (parent.width - width) / 2
                : statusWindow.page === "dock"
                    ? (ThemeManager.dockPosition === "left" ? statusWindow.dockSideOffset
                        : ThemeManager.dockPosition === "right" ? parent.width - width - statusWindow.dockSideOffset
                        : Math.max(sideInset, Math.min(parent.width - width - sideInset, statusWindow.dockApp.center - width / 2)))
                    : parent.width - width - sideInset
            y: statusWindow.page === "quick" ? 0 : statusWindow.page === "dock"
                ? Math.max(statusWindow.topOffset, ThemeManager.dockPosition === "bottom"
                    ? parent.height - statusWindow.bottomOffset - height
                    : Math.min(parent.height - height - 8, statusWindow.dockApp.center - height / 2))
                : statusWindow.topOffset
            width: statusWindow.page === "quick" ? parent.width
                : statusWindow.page === "overview" ? parent.width - 2 * sideInset
                : Math.min(preferredWidth, parent.width - 2 * sideInset)
            height: statusWindow.page === "quick" ? parent.height
                : statusWindow.page === "overview"
                ? Math.max(0, parent.height - y - statusWindow.bottomOffset)
                : implicitHeight

            readonly property int sideInset: parent.width < 650 ? 8 : Theme.desktopSideInset
            readonly property int preferredWidth: statusWindow.page === "session" ? 260
                : statusWindow.page === "clipboard" ? 380
                : statusWindow.page === "calendar" ? 340
                : statusWindow.page === "dock" ? WindowMetrics.MenuWidth : 350

            sourceComponent: {
                switch (statusWindow.page) {
                case "quick": return quick
                case "calendar": return calendar
                case "clipboard": return clipboard
                case "session": return session
                case "overview": return overview
                case "dock": return dockMenu
                default: return null
                }
            }
        }
    }

    Component {
        id: quick
        PulsePanel {
            onCloseRequested: statusWindow.close()
            onNotificationsRequested: statusWindow.notificationsRequested()
            onSessionRequested: statusWindow.sessionRequested()
        }
    }
    Component {
        id: clipboard
        ClipboardPanel {
            maximumListHeight: Math.max(45, Math.min(360, statusWindow.height - statusWindow.topOffset - 130))
            onCloseRequested: statusWindow.close()
        }
    }
    Component {
        id: calendar
        CalendarPanel { onCloseRequested: statusWindow.close() }
    }
    Component {
        id: session
        SessionPanel { onCloseRequested: statusWindow.close() }
    }
    Component {
        id: dockMenu
        DockMenu {
            app: statusWindow.dockApp
            onCloseRequested: statusWindow.close()
        }
    }
    Component {
        id: overview
        OverviewPanel { onCloseRequested: statusWindow.close() }
    }
}
