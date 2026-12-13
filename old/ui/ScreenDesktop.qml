import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

// Écran secondaire : fond d'écran, et barre et dock si « Barre et dock
// sur tous les écrans » est activé. Les panneaux (lanceur, paramètres
// rapides…) restent ceux de Main.qml, ouverts sur cet écran.
Window {
    id: screenWindow

    // Main.qml : fonctions d'ouverture des panneaux
    required property var desktop
    required property var screenInfo

    // Sans parent transitoire : Qt imposerait l'écran de Main.qml
    transientParent: null
    screen: screenInfo
    LayerShell.Window.screen: desktop.layerScreen(screenInfo)
    width: screen ? screen.width : 800
    height: screen ? screen.height : 600
    visible: true
    title: "Nashi Desktop"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    LayerShell.Window.scope: "desktop"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityOnDemand

    DesktopBackground {
        anchors.fill: parent
        originX: screenWindow.screen ? screenWindow.screen.virtualX : 0
        originY: screenWindow.screen ? screenWindow.screen.virtualY : 0
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onPressed: mouse => screenWindow.desktop.openDesktopMenu(mouse.x, mouse.y, screenWindow.screenInfo)
    }

    // Écrire sur ce bureau ouvre aussi la barre « Demande »
    Item {
        focus: true
        Keys.onPressed: event => {
            const shortcut = event.modifiers
                & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)
            if (ThemeManager.bottomStyle !== "bar" || shortcut
                    || event.text <= " " || event.text === "\u007f")
                return
            screenWindow.desktop.typeAhead(event.text, screenWindow.screenInfo)
            event.accepted = true
        }
    }

    Loader {
        active: ThemeManager.allScreens

        sourceComponent: TopWindow {
            shell: screenWindow
            transientParent: null
            screen: screenWindow.screenInfo
            LayerShell.Window.screen: screenWindow.desktop.layerScreen(screenWindow.screenInfo)

            onOpenPanel: page => screenWindow.desktop.toggleStatusPanel(page, screenWindow.screenInfo)
            onOpenNotifications: screenWindow.desktop.openNotificationsPanel(screenWindow.screenInfo)
            onShowTrayOverflow: screenWindow.desktop.toggleTrayOverflow(screenWindow.screenInfo)
        }
    }

    Loader {
        active: ThemeManager.allScreens

        sourceComponent: DockWindow {
            shell: screenWindow
            transientParent: null
            screen: screenWindow.screenInfo
            LayerShell.Window.screen: screenWindow.desktop.layerScreen(screenWindow.screenInfo)
            holdOpen: screenWindow.desktop.dockHeld
                && screenWindow.desktop.isPanelScreen(screenWindow.screenInfo)

            onToggleLauncher: screenWindow.desktop.toggleLauncher(screenWindow.screenInfo)
            onContextRequested: app => screenWindow.desktop.openDockMenu(app, screenWindow.screenInfo)
            onWindowPickerRequested: (windows, appName, appIcon, desktopId) =>
                screenWindow.desktop.openWindowPicker(windows, appName, appIcon, desktopId, screenWindow.screenInfo)
        }
    }
}
