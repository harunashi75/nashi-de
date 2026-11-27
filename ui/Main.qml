import QtQuick
import QtQuick.Window
import QtQuick.Shapes

import org.kde.layershell 1.0 as LayerShell

import "notifications"
import "island"

Window {
    id: rootWindow

    visible: true
    title: "Nashi Desktop"
    color: "transparent"

    flags: Qt.Window | Qt.FramelessWindowHint

    // Fond d'écran : surface layer-shell plein écran sur la couche
    // "Background" (sous toutes les fenêtres). L'exclusion zone à -1
    // lui fait ignorer les zones réservées par le panneau et le dock.
    LayerShell.Window.scope: "nashi-background"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    // ============================================================
    // Nashi Appearance
    // ============================================================

    readonly property string themeMode:
        ThemeManager ? ThemeManager.mode : "auto"

    readonly property bool darkMode:
        ThemeManager ? ThemeManager.dark : false

    readonly property string nashiPalette:
        ThemeManager ? ThemeManager.palette : "bubblegum"

    function setTheme(mode) {
        if (!ThemeManager)
            return

        ThemeManager.mode = mode
    }

    function cycleTheme() {
        if (!ThemeManager)
            return

        ThemeManager.cycleMode()
    }

    // ============================================================
    // Nashi Design Language 1.0
    // ============================================================

    // ------------------------------------------------------------
    // NDL Accent Palette
    //
    // Palette douce et chaleureuse (prune / lilas / sakura),
    // dans l'esprit d'Airi Mini : jamais de couleur criarde,
    // un accent lisible et un second ton pastel pour les dégradés.
    // ------------------------------------------------------------

    readonly property color accentColor:
        nashiPalette === "mint"
            ? "#4fb99c"
            : nashiPalette === "sky"
                ? "#6a9fe8"
                : "#d66fa2"

    readonly property color accentSecondaryColor:
        nashiPalette === "mint"
            ? "#bfe9dc"
            : nashiPalette === "sky"
                ? "#bfd8f7"
                : "#f6b9d1"

    readonly property color accentSoftColor:
        nashiPalette === "mint"
            ? Qt.rgba(79 / 255, 185 / 255, 156 / 255, 0.18)
            : nashiPalette === "sky"
                ? Qt.rgba(106 / 255, 159 / 255, 232 / 255, 0.18)
                : Qt.rgba(214 / 255, 111 / 255, 162 / 255, 0.16)

    readonly property color accentSofterColor:
        nashiPalette === "mint"
            ? Qt.rgba(79 / 255, 185 / 255, 156 / 255, 0.08)
            : nashiPalette === "sky"
                ? Qt.rgba(106 / 255, 159 / 255, 232 / 255, 0.08)
                : Qt.rgba(214 / 255, 111 / 255, 162 / 255, 0.08)

    readonly property color glowColor:
        nashiPalette === "mint"
            ? Qt.rgba(79 / 255, 185 / 255, 156 / 255, 0.25)
            : nashiPalette === "sky"
                ? Qt.rgba(106 / 255, 159 / 255, 232 / 255, 0.25)
                : Qt.rgba(214 / 255, 111 / 255, 162 / 255, 0.25)


    // ------------------------------------------------------------
    // NDL Typography
    //
    // Encre prune plutôt que noir ou gris-bleu : plus doux à l'oeil.
    // ------------------------------------------------------------

    readonly property color textColor:
        darkMode ? "#f7eefa" : "#33253c"

    readonly property color mutedTextColor:
        darkMode ? "#bcaac6" : "#705e76"

    readonly property color subtleTextColor:
        darkMode ? "#917f9c" : "#9a8aa3"

    readonly property string serifFamily:
        "Georgia, Noto Serif, Times New Roman, serif"


    // ------------------------------------------------------------
    // NDL Glass Surfaces
    // ------------------------------------------------------------

    readonly property color glassColor:
        darkMode
            ? Qt.rgba(38 / 255, 29 / 255, 48 / 255, 0.72)
            : Qt.rgba(255 / 255, 250 / 255, 253 / 255, 0.74)

    readonly property color strongGlassColor:
        darkMode
            ? Qt.rgba(40 / 255, 31 / 255, 51 / 255, 0.93)
            : Qt.rgba(255 / 255, 252 / 255, 254 / 255, 0.94)

    readonly property color cardColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.06)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.64)

    readonly property color borderColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.14)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.90)

    readonly property color hairlineColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.09)
            : Qt.rgba(121 / 255, 85 / 255, 139 / 255, 0.14)


    // ------------------------------------------------------------
    // NDL Tinted Surfaces
    // ------------------------------------------------------------

    readonly property color surfaceTintColor:
        nashiPalette === "mint"
            ? Qt.rgba(215 / 255, 250 / 255, 238 / 255,
                    darkMode ? 0.08 : 0.30)
            : nashiPalette === "sky"
                ? Qt.rgba(215 / 255, 232 / 255, 255 / 255,
                        darkMode ? 0.08 : 0.30)
                : Qt.rgba(255 / 255, 226 / 255, 238 / 255,
                        darkMode ? 0.08 : 0.32)

    readonly property color dockColor:
        nashiPalette === "mint"
            ? (darkMode
                ? Qt.rgba(24 / 255, 44 / 255, 40 / 255, 0.78)
                : Qt.rgba(240 / 255, 252 / 255, 247 / 255, 0.76))
            : nashiPalette === "sky"
                ? (darkMode
                    ? Qt.rgba(26 / 255, 36 / 255, 58 / 255, 0.78)
                    : Qt.rgba(241 / 255, 247 / 255, 255 / 255, 0.76))
                : (darkMode
                    ? Qt.rgba(46 / 255, 31 / 255, 50 / 255, 0.78)
                    : Qt.rgba(255 / 255, 245 / 255, 250 / 255, 0.76))

    readonly property color panelColor:
        surfaceTintColor

    readonly property color controlColor:
        strongGlassColor


    // ------------------------------------------------------------
    // NDL Geometry
    //
    // Grands rayons : tout est arrondi, rien n'a d'angle vif.
    // ------------------------------------------------------------

    readonly property int radiusSmall: 14
    readonly property int radiusMedium: 20
    readonly property int radiusLarge: 28
    readonly property int radiusXLarge: 36


    // ------------------------------------------------------------
    // NDL Motion
    // ------------------------------------------------------------

    readonly property int motionFast: 160
    readonly property int motionNormal: 260
    readonly property int motionSlow: 420

    // ------------------------------------------------------------
    // NDL Desktop Layout
    // ------------------------------------------------------------

    readonly property int desktopTopInset: 14
    readonly property int desktopSideInset: 18
    readonly property int desktopBottomInset: 18

    readonly property int islandHeight: 44
    readonly property int islandCollapsedWidth: 196
    readonly property int islandExpandedWidth: 365
    readonly property int islandExpandedHeight: 78

    readonly property int flowShelfWidth: 58
    readonly property int flowShelfButtonSize: 44

    readonly property int dockHeight: 74
    readonly property int dockRadius: 27
    readonly property int dockButtonSize: 55

    readonly property int systemStatusHeight: 38

    readonly property int desktopContentTop:
        desktopTopInset + islandHeight + 18

    readonly property int desktopContentBottom:
        desktopBottomInset + dockHeight + 20

    // ============================================================
    // NDL Desktop Atmosphere
    // ============================================================

    Item {
        id: desktopAtmosphere

        anchors.fill: parent

        // Base : un fond uni très doux, sur lequel on pose des lavis.
        Rectangle {
            anchors.fill: parent

            color: rootWindow.darkMode ? "#1a1421" : "#f6eaf3"

            Behavior on color {
                ColorAnimation {
                    duration: rootWindow.motionSlow
                }
            }
        }

        // Lavis radiaux (même recette que le fond d'Airi Mini).
        component Wash: Shape {
            id: wash

            property real cx: 0.5
            property real cy: 0.5
            property real reach: 0.6
            property color tint: "#ffffff"

            anchors.fill: parent

            ShapePath {
                strokeWidth: -1
                strokeColor: "transparent"

                fillGradient: RadialGradient {
                    centerX: wash.width * wash.cx
                    centerY: wash.height * wash.cy
                    focalX: centerX
                    focalY: centerY
                    centerRadius: wash.width * wash.reach

                    GradientStop {
                        position: 0
                        color: wash.tint
                    }

                    GradientStop {
                        position: 1
                        color: Qt.rgba(
                            wash.tint.r, wash.tint.g, wash.tint.b, 0
                        )
                    }
                }

                startX: 0
                startY: 0

                PathLine { x: wash.width; y: 0 }
                PathLine { x: wash.width; y: wash.height }
                PathLine { x: 0; y: wash.height }
                PathLine { x: 0; y: 0 }
            }
        }

        // Rose sakura, en haut à gauche
        Wash {
            cx: 0.06
            cy: 0.05
            reach: 0.62
            tint: rootWindow.darkMode
                ? Qt.rgba(120 / 255, 52 / 255, 96 / 255, 0.55)
                : Qt.rgba(247 / 255, 205 / 255, 226 / 255, 0.95)
        }

        // Lilas, en bas à droite
        Wash {
            cx: 0.95
            cy: 0.95
            reach: 0.58
            tint: rootWindow.darkMode
                ? Qt.rgba(70 / 255, 56 / 255, 130 / 255, 0.55)
                : Qt.rgba(214 / 255, 204 / 255, 244 / 255, 0.95)
        }

        // Pêche, très léger, en haut à droite
        Wash {
            cx: 0.88
            cy: 0.1
            reach: 0.36
            tint: rootWindow.darkMode
                ? Qt.rgba(140 / 255, 70 / 255, 80 / 255, 0.22)
                : Qt.rgba(253 / 255, 224 / 255, 214 / 255, 0.75)
        }

        // Halo central, pour que le milieu respire
        Wash {
            cx: 0.5
            cy: 0.42
            reach: 0.42
            tint: rootWindow.darkMode
                ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.03)
                : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.45)
        }
    }

    // ============================================================
    // NDL Desktop Structure
    // ============================================================

    Item {
        id: desktopLayout

        anchors.fill: parent

        // --------------------------------------------------------
        // Main desktop workspace
        //
        // Future home of:
        // - free widgets
        // - Nashi windows
        // - detached activities
        // - Flow content
        // --------------------------------------------------------

        Item {
            id: workspaceArea

            anchors {
                top: parent.top
                topMargin: rootWindow.desktopContentTop

                left: parent.left
                leftMargin: rootWindow.desktopSideInset

                right: parent.right
                rightMargin:
                    rootWindow.desktopSideInset
                    + rootWindow.flowShelfWidth
                    + 16

                bottom: parent.bottom
                bottomMargin: rootWindow.desktopContentBottom
            }
        }

        // --------------------------------------------------------
        // Dynamic Island zone
        // --------------------------------------------------------

        Item {
            id: islandZone

            width: rootWindow.islandCollapsedWidth
            height: rootWindow.islandHeight

            anchors {
                top: parent.top
                topMargin: rootWindow.desktopTopInset

                horizontalCenter: parent.horizontalCenter
            }
        }

        // --------------------------------------------------------
        // System Status zone
        // --------------------------------------------------------

        Item {
            id: systemStatusZone

            width: 220
            height: rootWindow.systemStatusHeight

            anchors {
                top: parent.top
                topMargin: 17

                right: parent.right
                rightMargin: 20
            }
        }

        // --------------------------------------------------------
        // Nashi Flow Shelf zone
        // --------------------------------------------------------

        Item {
            id: flowShelfZone

            width: rootWindow.flowShelfWidth

            anchors {
                top: parent.top
                topMargin: 80

                right: parent.right
                rightMargin: rootWindow.desktopSideInset

                bottom: parent.bottom
                bottomMargin:
                    rootWindow.desktopContentBottom + 10
            }
        }

        // --------------------------------------------------------
        // Dock zone
        // --------------------------------------------------------

        Item {
            id: dockZone

            height: rootWindow.dockHeight

            anchors {
                left: parent.left
                right: parent.right

                bottom: parent.bottom
                bottomMargin: rootWindow.desktopBottomInset
            }
        }
    }

    // ============================================================
    // Widgets du bureau (couche Background, sous les fenêtres)
    // ============================================================

    ClockCard {
        anchors.left: parent.left
        anchors.leftMargin: 24
        anchors.top: parent.top
        anchors.topMargin: 76

        textColor: rootWindow.textColor
        mutedColor: rootWindow.mutedTextColor
        glassColor: rootWindow.glassColor
        borderColor: rootWindow.borderColor
    }

    // ============================================================
    // Nashi Shell : surfaces layer-shell séparées
    // ============================================================

    // Déclencheurs partagés (pastille d'état, étagère, île)
    function openControlCenter() {
        statusPanel.close()
        popups.closeAll()
        dockPopup.openAt("control", mainDock.controlScreenX())
    }

    function openStatusPanel() {
        dockPopup.close()
        popups.closeAll()
        statusPanel.toggle()
    }

    function openNotificationsPanel() {
        statusPanel.close()
        dockPopup.close()
        popups.toggleNotifications()
    }

    // Haut : île dynamique au centre, pastille d'état à droite
    TopWindow {
        id: topBar

        shell: rootWindow

        onOpenStatusPanel: openStatusPanel()
        onOpenNotifications: openNotificationsPanel()
    }

    // Droite : étagère (centre de contrôle, notifications, thème)
    ShelfWindow {
        id: shelf

        shell: rootWindow

        onControlCenterRequested: openControlCenter()
        onNotificationsRequested: openNotificationsPanel()
    }

    // Popups : à gauche de l'étagère, sous la ligne de l'île
    PopupsWindow {
        id: popups

        shell: rootWindow

        topOffset: shelf.topOffset
        rightOffset: shelf.sideOffset + shelf.width + 12
    }

    Connections {
        target: NotificationManager

        function onNotificationAdded(notification) {
            popups.showNotification(notification)
        }
    }

    LauncherWindow {
        id: launcherWindow

        shell: rootWindow
    }

    // Raccourci global (KWin) : ouvre / ferme la Library
    Connections {
        target: Shortcuts

        function onLauncherRequested() {
            launcherWindow.toggle()
        }
    }

    PickerWindow {
        id: windowPicker

        shell: rootWindow
    }

    // Panneau d'état (pastille en haut à droite)
    StatusPanelWindow {
        id: statusPanel

        shell: rootWindow
    }

    // Bulles au-dessus du dock : Contrôles, Calculatrice
    DockPopupWindow {
        id: dockPopup

        shell: rootWindow

        bottomOffset: mainDock.reservedZone + 16
    }

    DockWindow {
        id: mainDock

        shell: rootWindow

        onToggleLauncher: launcherWindow.toggle()

        onPopupRequested: function(mode, screenX) {
            statusPanel.close()
            popups.closeAll()
            dockPopup.openAt(mode, screenX)
        }

        onWindowPickerRequested:
            function(windows, appName, appIcon, desktopId) {
                windowPicker.open(
                    windows, appName, appIcon, desktopId
                )
            }
    }
}
