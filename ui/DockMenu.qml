pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiUI

Rectangle {
    id: menu

    required property var app
    signal closeRequested()

    readonly property var windows: TaskManager.windowsForApp(app.id)
    readonly property var targetWindow: windows.find(window => window.active)
        || windows.find(window => !window.minimized) || windows[0]

    implicitWidth: WindowMetrics.MenuWidth
    implicitHeight: contents.implicitHeight + 2 * WindowMetrics.MenuPadding
    radius: Theme.radiusMenu
    color: Theme.panelColor
    border.color: Theme.withAlpha(Theme.textColor, 0.12)
    border.width: 1

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        id: contents

        anchors.fill: parent
        anchors.margins: WindowMetrics.MenuPadding
        spacing: WindowMetrics.MenuSpacing

        Text {
            Layout.fillWidth: true
            Layout.margins: 8
            text: menu.app.name
            color: Theme.mutedTextColor
            elide: Text.ElideRight
            font.pixelSize: 12
        }

        MenuAction {
            text: menu.targetWindow ? qsTr("Afficher") : qsTr("Ouvrir")
            onClicked: {
                const window = menu.targetWindow
                const desktopId = menu.app.id
                menu.closeRequested()
                if (window)
                    TaskManager.restoreWindow(window.internalId)
                else if (desktopId === "org.nashi.Settings")
                    AppLauncher.openSettings("")
                else
                    AppLauncher.launch(desktopId)
            }
        }

        MenuAction {
            visible: !!menu.targetWindow && menu.windows.length > 0
            enabled: !!menu.targetWindow && !menu.targetWindow.minimized
            text: TaskManager.spatialEnabled && menu.targetWindow && menu.targetWindow.spatial
                ? qsTr("Mettre en Dormant") : qsTr("Réduire")
            onClicked: {
                const id = menu.targetWindow.internalId
                menu.closeRequested()
                TaskManager.minimizeWindow(id)
            }
        }

        // Nashi Spatial, si la fenêtre est disposée
        MenuAction {
            visible: !!menu.targetWindow && !!menu.targetWindow.spatial
            text: menu.targetWindow && menu.targetWindow.spatial === "focus"
                ? qsTr("Revenir en Coexistence") : qsTr("Focus")
            onClicked: {
                const id = menu.targetWindow.internalId
                menu.closeRequested()
                TaskManager.focusSurface(id)
            }
        }

        MenuAction {
            visible: !!menu.targetWindow && menu.targetWindow.spatial === "coexist"
            enabled: !!menu.targetWindow && !menu.targetWindow.spatialLocked
            text: qsTr("Donner plus de place")
            onClicked: {
                const id = menu.targetWindow.internalId
                menu.closeRequested()
                TaskManager.resizeSurface(id, 1)
            }
        }

        MenuAction {
            visible: !!menu.targetWindow && menu.targetWindow.spatial === "coexist"
            enabled: !!menu.targetWindow && !menu.targetWindow.spatialLocked
            text: qsTr("Donner moins de place")
            onClicked: {
                const id = menu.targetWindow.internalId
                menu.closeRequested()
                TaskManager.resizeSurface(id, -1)
            }
        }

        MenuAction {
            visible: !!menu.targetWindow && !!menu.targetWindow.spatial
            text: menu.targetWindow && menu.targetWindow.spatialLocked
                ? qsTr("Libérer la disposition") : qsTr("Verrouiller la disposition")
            onClicked: {
                const id = menu.targetWindow.internalId
                menu.closeRequested()
                TaskManager.lockLayout(id)
            }
        }

        Repeater {
            model: menu.targetWindow && WorkspaceControl.count > 1 ? WorkspaceControl.desktopIds : []

            delegate: MenuAction {
                required property int index
                required property string modelData

                visible: !!menu.targetWindow && (menu.targetWindow.desktops.length !== 1
                    || menu.targetWindow.desktops[0] !== modelData)
                text: qsTr("Déplacer vers l’espace %1").arg(index + 1)
                onClicked: {
                    const id = menu.targetWindow.internalId
                    const desktop = modelData
                    menu.closeRequested()
                    TaskManager.moveWindow(id, desktop)
                }
            }
        }

        MenuAction {
            text: FavoritesManager.favorites.includes(menu.app.id) ? qsTr("Retirer du dock") : qsTr("Épingler au dock")
            onClicked: {
                const id = menu.app.id
                menu.closeRequested()
                FavoritesManager.toggleFavorite(id)
            }
        }

        MenuAction {
            visible: menu.windows.length > 0
            text: qsTr("Fermer")
            onClicked: {
                const id = menu.targetWindow.internalId
                menu.closeRequested()
                TaskManager.closeWindow(id)
            }
        }
    }

    component MenuAction: ShellButton {
        id: action

        Layout.fillWidth: true
        implicitHeight: WindowMetrics.MenuItemHeight
        quiet: true
        background: Rectangle {
            radius: WindowMetrics.MenuItemRadius
            color: action.hovered || action.visualFocus ? Theme.surfaceColor : "transparent"
        }

        contentItem: Text {
            leftPadding: 10
            text: action.text
            color: Theme.textColor
            opacity: action.enabled ? 1 : 0.45
            font.pixelSize: 13
            verticalAlignment: Text.AlignVCenter
        }
    }
}
