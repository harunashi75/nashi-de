pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Menu du clic droit sur le bureau (maquette : #quick-menu).
//
// Calque plein écran sur la couche "Overlay", affiché seulement quand
// le menu est ouvert ; un clic en dehors ou Échap le ferme, un autre
// clic droit le déplace.
Window {
    id: menuWindow

    property bool opened: false

    // Position du clic, en coordonnées écran
    property real menuX: 0
    property real menuY: 0

    signal libraryRequested()

    function openAt(x, y) {
        menuX = x
        menuY = y
        opened = true
        keyCatcher.forceActiveFocus()
    }

    function close() {
        opened = false
    }

    // Entrées : texte, icône symbolique, action
    readonly property var entries: [
        {
            text: "Nouveau terminal",
            icon: "utilities-terminal-symbolic",
            run: function() { AppLauncher.launch("org.kde.konsole") }
        },
        {
            text: "Dossier personnel",
            icon: "user-home-symbolic",
            run: function() { AppLauncher.launch("org.kde.dolphin") }
        },
        { separator: true },
        {
            text: Theme.darkMode ? "Passer en mode clair" : "Passer en mode sombre",
            icon: Theme.darkMode ? "weather-clear-symbolic" : "weather-clear-night-symbolic",
            run: function() {
                if (Theme.darkMode)
                    ThemeManager.setLightMode()
                else
                    ThemeManager.setDarkMode()
            }
        },
        {
            text: "Personnaliser Nashi",
            icon: "preferences-desktop-theme-symbolic",
            run: function() { AppLauncher.launch("org.nashi.Settings") }
        },
        {
            text: "Toutes les apps",
            icon: "view-app-grid-symbolic",
            run: function() { menuWindow.libraryRequested() }
        },
        { separator: true },
        {
            text: "Paramètres système",
            icon: "preferences-system-symbolic",
            run: function() { AppLauncher.launch("systemsettings") }
        }
    ]

    visible: opened
    title: "Nashi Desktop Menu"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-desktop-menu"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityExclusive

    Item {
        id: keyCatcher

        anchors.fill: parent

        Keys.onEscapePressed: menuWindow.close()
    }

    // Clic dehors : ferme ; clic droit : déplace le menu
    MouseArea {
        anchors.fill: parent

        acceptedButtons: Qt.LeftButton | Qt.RightButton

        onPressed: function(mouse) {
            if (mouse.button === Qt.RightButton)
                menuWindow.openAt(mouse.x, mouse.y)
            else
                menuWindow.close()
        }
    }

    Rectangle {
        id: menu

        width: 245
        height: column.implicitHeight + 16

        x: Math.min(menuWindow.menuX, menuWindow.width - width - 12)
        y: Math.min(menuWindow.menuY, menuWindow.height - height - 12)

        radius: 22

        color: Theme.controlColor
        border.color: Theme.borderColor
        border.width: 1

        opacity: menuWindow.opened ? 1 : 0
        scale: menuWindow.opened ? 1 : 0.96
        transformOrigin: Item.TopLeft

        Behavior on opacity {
            NumberAnimation {
                duration: 140 * Theme.motionScale
            }
        }

        Behavior on scale {
            NumberAnimation {
                duration: 140 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }

        // Les clics dans le menu ne le ferment pas
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
        }

        Column {
            id: column

            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: 8
            }

            Repeater {
                model: menuWindow.entries

                delegate: Item {
                    id: entry

                    required property var modelData

                    width: column.width
                    height: modelData.separator ? 11 : 41

                    Rectangle {
                        visible: entry.modelData.separator === true

                        anchors.centerIn: parent

                        width: parent.width - 20
                        height: 1

                        color: Theme.hairlineColor
                    }

                    Rectangle {
                        visible: entry.modelData.separator !== true

                        anchors.fill: parent

                        radius: Theme.radiusSmall

                        color: entryMouse.containsMouse
                            ? Theme.surfaceColor
                            : "transparent"

                        Row {
                            anchors.left: parent.left
                            anchors.leftMargin: 12
                            anchors.verticalCenter: parent.verticalCenter

                            spacing: 11

                            NIcon {
                                anchors.verticalCenter: parent.verticalCenter

                                name: entry.modelData.icon || ""
                                tint: entryMouse.containsMouse
                                    ? Theme.accentTextColor
                                    : Theme.mutedTextColor
                                size: 16
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter

                                text: entry.modelData.text || ""
                                color: Theme.textColor
                                font.pixelSize: 13
                            }
                        }

                        MouseArea {
                            id: entryMouse

                            anchors.fill: parent

                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor

                            onClicked: {
                                menuWindow.close()
                                entry.modelData.run()
                            }
                        }
                    }
                }
            }
        }
    }
}
