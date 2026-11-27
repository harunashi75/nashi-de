import QtQuick
import QtQuick.Window

import "notifications"
import "island"

Window {
    id: rootWindow

    visible: true
    title: "Nova Desktop"
    color: "transparent"

    flags: Qt.Window | Qt.FramelessWindowHint
    visibility: Window.FullScreen

    // ============================================================
    // Nova Appearance
    // ============================================================

    readonly property string themeMode:
        ThemeManager ? ThemeManager.mode : "auto"

    readonly property bool darkMode:
        ThemeManager ? ThemeManager.dark : false

    readonly property string novaPalette:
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
    // Nova Design Language 1.0
    // ============================================================

    // ------------------------------------------------------------
    // NDL Accent Palette
    // ------------------------------------------------------------

    readonly property color accentColor:
        novaPalette === "mint"
            ? "#35c7a2"
            : novaPalette === "sky"
                ? "#49bfe8"
                : "#ff85a1"

    readonly property color accentSecondaryColor:
        novaPalette === "mint"
            ? "#a8e6cf"
            : novaPalette === "sky"
                ? "#91ddff"
                : "#ffd166"

    readonly property color accentSoftColor:
        novaPalette === "mint"
            ? Qt.rgba(53 / 255, 199 / 255, 162 / 255, 0.18)
            : novaPalette === "sky"
                ? Qt.rgba(73 / 255, 191 / 255, 232 / 255, 0.18)
                : Qt.rgba(255 / 255, 133 / 255, 161 / 255, 0.18)

    readonly property color accentSofterColor:
        novaPalette === "mint"
            ? Qt.rgba(53 / 255, 199 / 255, 162 / 255, 0.08)
            : novaPalette === "sky"
                ? Qt.rgba(73 / 255, 191 / 255, 232 / 255, 0.08)
                : Qt.rgba(255 / 255, 133 / 255, 161 / 255, 0.08)

    readonly property color glowColor:
        novaPalette === "mint"
            ? Qt.rgba(53 / 255, 199 / 255, 162 / 255, 0.27)
            : novaPalette === "sky"
                ? Qt.rgba(73 / 255, 191 / 255, 232 / 255, 0.28)
                : Qt.rgba(255 / 255, 133 / 255, 161 / 255, 0.30)


    // ------------------------------------------------------------
    // NDL Typography
    // ------------------------------------------------------------

    readonly property color textColor:
        darkMode ? "#f8f9fa" : "#2b2d42"

    readonly property color mutedTextColor:
        darkMode ? "#a0aab8" : "#7d8597"

    readonly property color subtleTextColor:
        darkMode ? "#858e9c" : "#8b929d"


    // ------------------------------------------------------------
    // NDL Glass Surfaces
    // ------------------------------------------------------------

    readonly property color glassColor:
        darkMode
            ? Qt.rgba(26 / 255, 29 / 255, 45 / 255, 0.65)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.65)

    readonly property color strongGlassColor:
        darkMode
            ? Qt.rgba(26 / 255, 29 / 255, 45 / 255, 0.88)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.85)

    readonly property color cardColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.06)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.55)

    readonly property color borderColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.12)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.80)

    readonly property color hairlineColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.08)
            : Qt.rgba(43 / 255, 45 / 255, 66 / 255, 0.07)


    // ------------------------------------------------------------
    // NDL Tinted Surfaces
    // ------------------------------------------------------------

    readonly property color surfaceTintColor:
        novaPalette === "mint"
            ? Qt.rgba(215 / 255, 250 / 255, 238 / 255,
                    darkMode ? 0.09 : 0.30)
            : novaPalette === "sky"
                ? Qt.rgba(215 / 255, 242 / 255, 255 / 255,
                        darkMode ? 0.09 : 0.31)
                : Qt.rgba(255 / 255, 221 / 255, 233 / 255,
                        darkMode ? 0.09 : 0.30)

    readonly property color dockColor:
        novaPalette === "mint"
            ? (darkMode
                ? Qt.rgba(19 / 255, 42 / 255, 36 / 255, 0.76)
                : Qt.rgba(232 / 255, 252 / 255, 245 / 255, 0.68))
            : novaPalette === "sky"
                ? (darkMode
                    ? Qt.rgba(18 / 255, 35 / 255, 48 / 255, 0.76)
                    : Qt.rgba(231 / 255, 247 / 255, 255 / 255, 0.69))
                : (darkMode
                    ? Qt.rgba(39 / 255, 25 / 255, 36 / 255, 0.76)
                    : Qt.rgba(255 / 255, 239 / 255, 245 / 255, 0.68))

    readonly property color panelColor:
        surfaceTintColor

    readonly property color controlColor:
        strongGlassColor


    // ------------------------------------------------------------
    // NDL Geometry
    // ------------------------------------------------------------

    readonly property int radiusSmall: 12
    readonly property int radiusMedium: 18
    readonly property int radiusLarge: 24
    readonly property int radiusXLarge: 32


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

        // --------------------------------------------------------
        // Base wallpaper
        // --------------------------------------------------------

        Rectangle {
            anchors.fill: parent

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0.0

                    color:
                        rootWindow.novaPalette === "mint"
                            ? (rootWindow.darkMode ? "#102822" : "#dff9ef")
                            : rootWindow.novaPalette === "sky"
                                ? (rootWindow.darkMode ? "#102536" : "#def4ff")
                                : (rootWindow.darkMode ? "#301d29" : "#ffe1eb")

                    Behavior on color {
                        ColorAnimation {
                            duration: rootWindow.motionSlow
                        }
                    }
                }

                GradientStop {
                    position: 0.48

                    color:
                        rootWindow.novaPalette === "mint"
                            ? (rootWindow.darkMode ? "#151f23" : "#edf9f5")
                            : rootWindow.novaPalette === "sky"
                                ? (rootWindow.darkMode ? "#151d2b" : "#edf5ff")
                                : (rootWindow.darkMode ? "#1d1828" : "#f5e8ff")

                    Behavior on color {
                        ColorAnimation {
                            duration: rootWindow.motionSlow
                        }
                    }
                }

                GradientStop {
                    position: 1.0

                    color:
                        rootWindow.novaPalette === "mint"
                            ? (rootWindow.darkMode ? "#10151c" : "#e7f2ff")
                            : rootWindow.novaPalette === "sky"
                                ? (rootWindow.darkMode ? "#10141f" : "#eee9ff")
                                : (rootWindow.darkMode ? "#111520" : "#e7f0ff")

                    Behavior on color {
                        ColorAnimation {
                            duration: rootWindow.motionSlow
                        }
                    }
                }
            }
        }

        // --------------------------------------------------------
        // Primary atmosphere
        // --------------------------------------------------------

        Rectangle {
            width: parent.width * 0.72
            height: width

            x: -width * 0.30
            y: -height * 0.42

            radius: width / 2

            color:
                rootWindow.novaPalette === "mint"
                    ? Qt.rgba(
                        53 / 255,
                        199 / 255,
                        162 / 255,
                        rootWindow.darkMode ? 0.16 : 0.24
                    )
                    : rootWindow.novaPalette === "sky"
                        ? Qt.rgba(
                            73 / 255,
                            191 / 255,
                            232 / 255,
                            rootWindow.darkMode ? 0.17 : 0.25
                        )
                        : Qt.rgba(
                            255 / 255,
                            133 / 255,
                            161 / 255,
                            rootWindow.darkMode ? 0.18 : 0.28
                        )

            Behavior on color {
                ColorAnimation {
                    duration: rootWindow.motionSlow
                }
            }
        }

        // --------------------------------------------------------
        // Secondary atmosphere
        // --------------------------------------------------------

        Rectangle {
            width: parent.width * 0.62
            height: width

            x: parent.width * 0.58
            y: -height * 0.24

            radius: width / 2

            color:
                rootWindow.novaPalette === "mint"
                    ? Qt.rgba(
                        168 / 255,
                        230 / 255,
                        207 / 255,
                        rootWindow.darkMode ? 0.10 : 0.34
                    )
                    : rootWindow.novaPalette === "sky"
                        ? Qt.rgba(
                            145 / 255,
                            221 / 255,
                            255 / 255,
                            rootWindow.darkMode ? 0.11 : 0.36
                        )
                        : Qt.rgba(
                            255 / 255,
                            209 / 255,
                            102 / 255,
                            rootWindow.darkMode ? 0.10 : 0.30
                        )

            Behavior on color {
                ColorAnimation {
                    duration: rootWindow.motionSlow
                }
            }
        }

        // --------------------------------------------------------
        // Lower ambient bloom
        // --------------------------------------------------------

        Rectangle {
            width: parent.width * 0.70
            height: width

            x: parent.width * 0.43
            y: parent.height * 0.55

            radius: width / 2

            color:
                rootWindow.novaPalette === "mint"
                    ? Qt.rgba(
                        180 / 255,
                        225 / 255,
                        255 / 255,
                        rootWindow.darkMode ? 0.08 : 0.25
                    )
                    : rootWindow.novaPalette === "sky"
                        ? Qt.rgba(
                            196 / 255,
                            179 / 255,
                            255 / 255,
                            rootWindow.darkMode ? 0.09 : 0.27
                        )
                        : Qt.rgba(
                            181 / 255,
                            206 / 255,
                            255 / 255,
                            rootWindow.darkMode ? 0.09 : 0.27
                        )

            Behavior on color {
                ColorAnimation {
                    duration: rootWindow.motionSlow
                }
            }
        }

        // --------------------------------------------------------
        // Soft center veil
        // Gives Nova the milky / dreamy NDL atmosphere
        // --------------------------------------------------------

        Rectangle {
            anchors.fill: parent

            color:
                rootWindow.darkMode
                    ? Qt.rgba(8 / 255, 10 / 255, 17 / 255, 0.08)
                    : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.10)

            Behavior on color {
                ColorAnimation {
                    duration: rootWindow.motionSlow
                }
            }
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
        // - Nova windows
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
        // Nova Flow Shelf zone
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
    // Nova Shell
    // ============================================================

    PanelTop {
        id: topPanel

        anchors.top: parent.top
        anchors.topMargin: 10

        anchors.left: parent.left
        anchors.leftMargin: 12

        anchors.right: parent.right
        anchors.rightMargin: 12

        onOpenQuickSettings: {
            notificationCenter.close()
            quickSettings.toggle()
        }

        onOpenNotifications: {
            quickSettings.close()
            notificationCenter.toggle()
        }
    }

    DynamicIsland {
        id: dynamicIsland

        anchors {
            top: parent.top
            topMargin: rootWindow.desktopTopInset
            horizontalCenter: parent.horizontalCenter
        }

        accentColor: rootWindow.accentColor
        accentSecondaryColor: rootWindow.accentSecondaryColor
        mutedColor: rootWindow.mutedTextColor

        motionFast: rootWindow.motionFast
        motionNormal: rootWindow.motionNormal
        motionSlow: rootWindow.motionSlow

        notificationCount:
            NotificationManager
                ? NotificationManager.count
                : 0

        unreadNotificationCount:
            NotificationManager
                ? NotificationManager.unreadCount
                : 0

        onNotificationsRequested: {
            quickSettings.close()
            notificationCenter.toggle()
        }

        z: 100
    }

    QuickSettings {
        id: quickSettings

        anchors.top: topPanel.bottom
        anchors.topMargin: 12
        anchors.right: topPanel.right
    }

    NotificationCenter {
        id: notificationCenter

        anchors.top: topPanel.bottom
        anchors.topMargin: 12

        anchors.right: topPanel.right

        visible: false

        textColor: rootWindow.textColor
        mutedColor: rootWindow.mutedTextColor
        accentColor: rootWindow.accentColor

        surfaceColor: rootWindow.strongGlassColor
        cardColor: rootWindow.cardColor
        hairlineColor: rootWindow.hairlineColor
    }

    NotificationPopup {
        id: notificationPopup

        anchors {
            top: topPanel.bottom
            right: parent.right

            topMargin: 12
            rightMargin: 16
        }

        z: 100

        popupColor: rootWindow.strongGlassColor
        borderColor: rootWindow.hairlineColor
        textColor: rootWindow.textColor
        mutedColor: rootWindow.mutedTextColor
    }

    Connections {
        target: NotificationManager

        function onNotificationAdded(notification) {
            notificationPopup.showNotification(
                notification
            )
        }
    }

    Dock {
        id: mainDock

        anchors.bottom: parent.bottom
        anchors.bottomMargin: rootWindow.desktopBottomInset
        anchors.horizontalCenter: parent.horizontalCenter

        onToggleLauncher:
            topPanel.triggerLauncher()

        onWindowPickerRequested:
            function(
                windows,
                appName,
                appIcon,
                desktopId
            ) {
                windowPicker.open(
                    windows,
                    appName,
                    appIcon,
                    desktopId
                )
            }
    }

    WindowPicker {
        id: windowPicker
    }
}