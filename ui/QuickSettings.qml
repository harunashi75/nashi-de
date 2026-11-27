import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "quicksettings"

Rectangle {
    id: quickRoot

    width: 340
    height: contentColumn.implicitHeight + 36

    radius: 30
    z: 200

    visible: false

    readonly property var nashiRoot:
        Window.window

    readonly property color nashiText:
        nashiRoot && nashiRoot.textColor !== undefined
            ? nashiRoot.textColor
            : "#f5f7fa"

    readonly property color nashiMuted:
        nashiRoot && nashiRoot.mutedTextColor !== undefined
            ? nashiRoot.mutedTextColor
            : "#aab2bf"

    readonly property color nashiSubtle:
        nashiRoot && nashiRoot.subtleTextColor !== undefined
            ? nashiRoot.subtleTextColor
            : "#858e9c"

    readonly property color nashiControl:
        nashiRoot && nashiRoot.controlColor !== undefined
            ? nashiRoot.controlColor
            : Qt.rgba(0.11, 0.12, 0.14, 0.82)

    readonly property color nashiBorder:
        nashiRoot && nashiRoot.borderColor !== undefined
            ? nashiRoot.borderColor
            : Qt.rgba(1, 1, 1, 0.12)

    readonly property color nashiHairline:
        nashiRoot && nashiRoot.hairlineColor !== undefined
            ? nashiRoot.hairlineColor
            : Qt.rgba(1, 1, 1, 0.08)

    readonly property color nashiAccent:
        nashiRoot && nashiRoot.accentColor !== undefined
            ? nashiRoot.accentColor
            : "#007aff"

    color: nashiControl

    border.color: nashiBorder
    border.width: 1

    opacity: visible ? 1 : 0

    function toggle() {
        if (visible) {
            close()
        } else {
            open()
        }
    }

    function open() {
        visible = true
        openAnimation.restart()
    }

    function close() {
        visible = false
    }

    // ============================================================
    // Animation
    // ============================================================

    transform: Translate {
        id: panelTranslate
        y: 0
    }

    ParallelAnimation {
        id: openAnimation

        NumberAnimation {
            target: quickRoot
            property: "opacity"

            from: 0
            to: 1

            duration: 150
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: panelTranslate
            property: "y"

            from: -6
            to: 0

            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    // ============================================================
    // Contenu
    // ============================================================

    ColumnLayout {
        id: contentColumn

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        anchors.margins: 18

        spacing: 12

        // ========================================================
        // Header
        // ========================================================

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true

                text: "Centre de contrôle"

                color: quickRoot.nashiText

                font.pixelSize: 15
                font.weight: Font.DemiBold
            }

            Text {
                id: dateText

                color: quickRoot.nashiMuted
                font.pixelSize: 10

                Timer {
                    interval: 30000
                    running: true
                    repeat: true
                    triggeredOnStart: true

                    onTriggered: {
                        const date = new Date()

                        dateText.text =
                            date.toLocaleDateString(
                                Qt.locale(),
                                "ddd d MMM"
                            )
                    }
                }
            }
        }

        // ========================================================
        // Première grille
        // ========================================================

        GridLayout {
            Layout.fillWidth: true

            columns: 2

            columnSpacing: 8
            rowSpacing: 8

            // ====================================================
            // Network
            // ====================================================

            NetworkCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                accentColor: quickRoot.nashiAccent
                hairlineColor: quickRoot.nashiHairline
            }

            // ====================================================
            // Appearance
            // ====================================================

            AppearanceCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                hairlineColor: quickRoot.nashiHairline

                themeMode:
                    quickRoot.nashiRoot
                        ? quickRoot.nashiRoot.themeMode
                        : "auto"

                nashiPalette:
                    quickRoot.nashiRoot
                        ? quickRoot.nashiRoot.nashiPalette
                        : "bubblegum"

                onCycleThemeRequested: {
                    if (quickRoot.nashiRoot) {
                        quickRoot.nashiRoot.cycleTheme()
                    }
                }

                onPaletteRequested: function(paletteName) {
                    if (!ThemeManager)
                        return

                    if (paletteName === "bubblegum") {
                        ThemeManager.setBubblegumPalette()
                    } else if (paletteName === "mint") {
                        ThemeManager.setMintPalette()
                    } else if (paletteName === "sky") {
                        ThemeManager.setSkyPalette()
                    }
                }
            }

            // ====================================================
            // Bluetooth
            // ====================================================

            BluetoothCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                controlColor: quickRoot.nashiControl
                accentColor: quickRoot.nashiAccent
                hairlineColor: quickRoot.nashiHairline
            }

            // ====================================================
            // Focus
            // ====================================================

            FocusCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                accentColor: quickRoot.nashiAccent
                hairlineColor: quickRoot.nashiHairline
            }
        }

        // ========================================================
        // Volume
        // ========================================================

        VolumeSlider {
            textColor: quickRoot.nashiText
            mutedColor: quickRoot.nashiMuted
            accentColor: quickRoot.nashiAccent
            hairlineColor: quickRoot.nashiHairline
        }

        // ========================================================
        // Brightness
        // ========================================================

        BrightnessSlider {
            accentColor: quickRoot.nashiAccent
            textColor: quickRoot.nashiText
            mutedColor: quickRoot.nashiMuted
            hairlineColor: quickRoot.nashiHairline
        }

        // ========================================================
        // Bas du Control Center
        // ========================================================

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2

            Text {
                Layout.fillWidth: true

                text: "Nashi"

                color: quickRoot.nashiMuted
                font.family: quickRoot.nashiRoot
                    && quickRoot.nashiRoot.serifFamily !== undefined
                    ? quickRoot.nashiRoot.serifFamily
                    : "serif"
                font.pixelSize: 13
            }

            Text {
                text: {
                    if (!nashiRoot)
                        return ""

                    if (nashiRoot.themeMode === "dark")
                        return "Sombre"

                    if (nashiRoot.themeMode === "light")
                        return "Clair"

                    return "Auto"
                }

                color: quickRoot.nashiSubtle
                font.pixelSize: 9
            }
        }
    }
}