pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import QtQuick.Shapes

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Menu du clic droit sur le bureau : une constellation qui s'ouvre sous le
// curseur, une étoile par choix.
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

    // Déploiement de la constellation, de 0 à 1
    property real born: 0

    function openAt(x, y) {
        menuX = x
        menuY = y
        born = 0
        unfold.restart()
        opened = true
        keyCatcher.forceActiveFocus()
    }

    function close() {
        opened = false
    }

    // Les choix, dans le sens des aiguilles d'une montre depuis le haut
    readonly property var entries: [
        {
            text: qsTr("Ouvrir les fichiers"),
            tone: "#9fd0ff",
            run: function() { AppLauncher.launchFirstAvailable(["org.nashi.Files", "org.kde.dolphin", "org.gnome.Nautilus"]) }
        },
        {
            text: qsTr("Ouvrir le terminal"),
            tone: "#b39dff",
            run: function() { AppLauncher.launchFirstAvailable(["org.nashi.Terminal", "org.kde.konsole", "org.gnome.Console"]) }
        },
        {
            text: qsTr("Capture d’écran"),
            tone: "#f59ad8",
            run: function() { AppLauncher.launch("org.nashi.Shot") }
        },
        {
            text: qsTr("Afficher le bureau"),
            tone: "#8ff0c8",
            run: function() { AppLauncher.showDesktop() }
        },
        {
            text: qsTr("Réglages"),
            tone: "#b39dff",
            run: function() { AppLauncher.openSettings("") }
        },
        {
            text: qsTr("Réglages d’affichage"),
            tone: "#94bfff",
            run: function() { AppLauncher.openSettings("display") }
        },
        {
            text: qsTr("Personnaliser"),
            tone: "#ffd08a",
            run: function() { AppLauncher.openSettings("appearance") }
        },
        {
            text: qsTr("Actualiser le bureau"),
            tone: "#8fe6f5",
            run: function() { menuWindow.refreshRequested() }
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
        current = current < 0 ? (step > 0 ? 0 : entries.length - 1)
                              : (current + step + entries.length) % entries.length
    }

    function activate() {
        const entry = entries[current]
        if (!entry)
            return
        close()
        entry.run()
    }

    NumberAnimation {
        id: unfold
        target: menuWindow
        property: "born"
        from: 0
        to: 1
        duration: Theme.reduceMotion ? 0 : 420
        easing.type: Easing.OutCubic
    }

    Item {
        id: keyCatcher

        anchors.fill: parent

        Keys.onEscapePressed: menuWindow.close()
        Keys.onUpPressed: menuWindow.move(-1)
        Keys.onLeftPressed: menuWindow.move(-1)
        Keys.onDownPressed: menuWindow.move(1)
        Keys.onRightPressed: menuWindow.move(1)
        Keys.onTabPressed: menuWindow.move(1)
        Keys.onBacktabPressed: menuWindow.move(-1)
        Keys.onReturnPressed: menuWindow.activate()
        Keys.onEnterPressed: menuWindow.activate()
        Keys.onSpacePressed: menuWindow.activate()
    }

    // Le bureau s'efface un peu derrière la constellation
    Rectangle {
        anchors.fill: parent
        color: Theme.flowLight ? "#e4e0f5" : "#06050c"
        opacity: menuWindow.born * 0.6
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

    Item {
        id: constellation

        // Loin des bords, pour que les noms tiennent dans l'écran
        x: Math.max(300, Math.min(menuWindow.menuX, menuWindow.width - 300))
        y: Math.max(160, Math.min(menuWindow.menuY, menuWindow.height - 160))

        readonly property real reach: 112 * menuWindow.born
        function angle(index) {
            return -Math.PI / 2 + (index + 0.5) * Math.PI * 2 / menuWindow.entries.length
        }

        Shape {
            id: halo
            x: -width / 2
            y: -height / 2
            width: 400
            height: 400
            opacity: menuWindow.born
            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: 200
                    centerY: 200
                    focalX: centerX
                    focalY: centerY
                    centerRadius: 200
                    GradientStop { position: 0; color: Theme.withAlpha(Theme.accentColor, 0.22) }
                    GradientStop { position: 1; color: Theme.withAlpha(Theme.accentColor, 0) }
                }
                PathRectangle { width: halo.width; height: halo.height }
            }
        }

        // Le fil qui relie les étoiles
        Repeater {
            model: menuWindow.entries.length

            delegate: Rectangle {
                required property int index
                readonly property real fromX: Math.cos(constellation.angle(index)) * constellation.reach
                readonly property real fromY: Math.sin(constellation.angle(index)) * constellation.reach
                readonly property real dx: Math.cos(constellation.angle(index + 1)) * constellation.reach - fromX
                readonly property real dy: Math.sin(constellation.angle(index + 1)) * constellation.reach - fromY

                x: fromX
                y: fromY
                width: Math.hypot(dx, dy)
                height: 1
                antialiasing: true
                transformOrigin: Item.Left
                rotation: Math.atan2(dy, dx) * 180 / Math.PI
                color: Theme.withAlpha(Theme.accentColor, 0.3)
            }
        }

        Rectangle {
            x: -4
            y: -4
            width: 8
            height: 8
            radius: 4
            color: Theme.accentTextColor
        }

        Repeater {
            model: menuWindow.entries

            delegate: Item {
                id: entry

                required property var modelData
                required property int index

                readonly property bool toRight: Math.cos(constellation.angle(index)) > 0
                readonly property bool over: star.containsMouse || name.containsMouse
                    || menuWindow.current === index
                readonly property color tone: modelData.tone

                function choose() {
                    menuWindow.close()
                    modelData.run()
                }

                x: Math.cos(constellation.angle(index)) * constellation.reach
                y: Math.sin(constellation.angle(index)) * constellation.reach
                opacity: menuWindow.born

                Accessible.role: Accessible.MenuItem
                Accessible.name: modelData.text
                Accessible.focused: menuWindow.current === index
                Accessible.onPressAction: entry.choose()

                Rectangle {
                    x: -width / 2
                    y: -height / 2
                    width: entry.over ? 40 : 24
                    height: width
                    radius: width / 2
                    color: Theme.withAlpha(entry.tone, entry.over ? 0.35 : 0.18)
                    Behavior on width { NumberAnimation { duration: Theme.motionSlow } }
                }
                Rectangle {
                    x: -width / 2
                    y: -height / 2
                    width: entry.over ? 18 : 12
                    height: width
                    radius: width / 2
                    color: entry.tone
                    Behavior on width { NumberAnimation { duration: Theme.motionSlow } }
                }
                // Des MouseArea : le clic ne passe pas au fond, qui fermerait
                // le menu avant le choix
                MouseArea {
                    id: star
                    x: -18
                    y: -18
                    width: 36
                    height: 36
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: entry.choose()
                }
                Text {
                    x: entry.toRight ? 18 : -18 - width
                    y: -height / 2
                    text: entry.modelData.text
                    color: entry.over ? Theme.textColor : Theme.withAlpha(Theme.textColor, 0.82)
                    font { family: "Ubuntu"; pixelSize: 14 }

                    MouseArea {
                        id: name
                        anchors.fill: parent
                        anchors.margins: -6
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: entry.choose()
                    }
                }
            }
        }
    }
}
