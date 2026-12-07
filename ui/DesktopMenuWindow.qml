pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Menu du clic droit sur le bureau (maquette Nashi DE 1.1 : #contextmenu).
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

    // « Actualiser le bureau » : relire la liste des applications
    signal refreshRequested()

    function openAt(x, y) {
        menuX = x
        menuY = y
        opened = true
        keyCatcher.forceActiveFocus()
    }

    function close() {
        opened = false
    }

    // Entrées de la maquette (#contextmenu) : texte, icône, action
    readonly property var entries: [
        {
            text: qsTr("Ouvrir les fichiers"),
            icon: "system-file-manager-symbolic",
            run: function() { AppLauncher.launchFirstAvailable(["org.nashi.Files", "org.kde.dolphin", "org.gnome.Nautilus"]) }
        },
        {
            text: qsTr("Ouvrir le terminal"),
            icon: "utilities-terminal-symbolic",
            run: function() { AppLauncher.launchFirstAvailable(["org.nashi.Terminal", "org.kde.konsole", "org.gnome.Console"]) }
        },
        {
            text: qsTr("Capture d’écran"),
            iconSource: "qrc:/qt/qml/NashiKit/icons/app-shot.svg",
            run: function() { AppLauncher.launch("org.nashi.Shot") }
        },
        { separator: true },
        {
            text: qsTr("Actualiser le bureau"),
            icon: "view-refresh-symbolic",
            run: function() { menuWindow.refreshRequested() }
        },
        {
            text: qsTr("Afficher le bureau"),
            icon: "user-desktop-symbolic",
            run: function() { AppLauncher.showDesktop() }
        },
        { separator: true },
        {
            text: qsTr("Personnaliser"),
            iconSource: "qrc:/qt/qml/NashiKit/icons/settings-appearance.svg",
            run: function() { AppLauncher.openSettings("appearance") }
        },
        {
            text: qsTr("Réglages d’affichage"),
            icon: "video-display-symbolic",
            run: function() { AppLauncher.openSettings("display") }
        },
        {
            text: qsTr("Réglages"),
            icon: "preferences-system-symbolic",
            run: function() { AppLauncher.openSettings("") }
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

    property int current: -1
    onVisibleChanged: current = -1

    function move(step) {
        let next = current
        do
            next = (next + step + entries.length) % entries.length
        while (entries[next].separator)
        current = next
    }

    function activate() {
        const entry = entries[current]
        if (!entry)
            return
        close()
        entry.run()
    }

    Item {
        id: keyCatcher

        anchors.fill: parent

        Keys.onEscapePressed: menuWindow.close()
        Keys.onUpPressed: menuWindow.move(-1)
        Keys.onDownPressed: menuWindow.move(1)
        Keys.onReturnPressed: menuWindow.activate()
        Keys.onEnterPressed: menuWindow.activate()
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

        width: WindowMetrics.MenuWidth
        height: column.implicitHeight + 2 * WindowMetrics.MenuPadding

        x: Math.min(menuWindow.menuX, menuWindow.width - width - 12)
        y: Math.min(menuWindow.menuY, menuWindow.height - height - 12)

        radius: Theme.radiusMenu

        color: Theme.controlColor
        border.color: Theme.withAlpha(Theme.textColor, 0.12)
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
                margins: WindowMetrics.MenuPadding
            }

            Repeater {
                model: menuWindow.entries

                delegate: Item {
                    id: entry

                    required property var modelData
                    required property int index

                    width: column.width
                    height: modelData.separator ? 9 : WindowMetrics.MenuItemHeight

                    Accessible.role: modelData.separator
                        ? Accessible.Separator : Accessible.MenuItem
                    Accessible.name: modelData.text || ""
                    Accessible.focused: menuWindow.current === index
                    Accessible.onPressAction: {
                        menuWindow.close()
                        modelData.run()
                    }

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

                        radius: WindowMetrics.MenuItemRadius

                        color: entryMouse.containsMouse || menuWindow.current === entry.index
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
                                source: entry.modelData.iconSource || ""
                                tint: entryMouse.containsMouse
                                    ? Theme.accentTextColor
                                    : Theme.textColor
                                size: 18
                                horizontalPadding: 0
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter

                                text: entry.modelData.text || ""
                                color: Theme.textColor
                                font.pixelSize: WindowMetrics.MenuFontSize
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
