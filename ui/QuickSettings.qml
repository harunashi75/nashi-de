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

    readonly property var novaRoot:
        Window.window

    readonly property color novaText:
        novaRoot && novaRoot.textColor !== undefined
            ? novaRoot.textColor
            : "#f5f7fa"

    readonly property color novaMuted:
        novaRoot && novaRoot.mutedTextColor !== undefined
            ? novaRoot.mutedTextColor
            : "#aab2bf"

    readonly property color novaSubtle:
        novaRoot && novaRoot.subtleTextColor !== undefined
            ? novaRoot.subtleTextColor
            : "#858e9c"

    readonly property color novaControl:
        novaRoot && novaRoot.controlColor !== undefined
            ? novaRoot.controlColor
            : Qt.rgba(0.11, 0.12, 0.14, 0.82)

    readonly property color novaBorder:
        novaRoot && novaRoot.borderColor !== undefined
            ? novaRoot.borderColor
            : Qt.rgba(1, 1, 1, 0.12)

    readonly property color novaHairline:
        novaRoot && novaRoot.hairlineColor !== undefined
            ? novaRoot.hairlineColor
            : Qt.rgba(1, 1, 1, 0.08)

    readonly property color novaAccent:
        novaRoot && novaRoot.accentColor !== undefined
            ? novaRoot.accentColor
            : "#007aff"

    color: novaControl

    border.color: novaBorder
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

                color: quickRoot.novaText

                font.pixelSize: 15
                font.weight: Font.DemiBold
            }

            Text {
                id: dateText

                color: quickRoot.novaMuted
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
                textColor: quickRoot.novaText
                mutedColor: quickRoot.novaMuted
                accentColor: quickRoot.novaAccent
                hairlineColor: quickRoot.novaHairline
            }

            // ====================================================
            // Appearance
            // ====================================================

            AppearanceCard {
                textColor: quickRoot.novaText
                mutedColor: quickRoot.novaMuted
                hairlineColor: quickRoot.novaHairline

                themeMode:
                    quickRoot.novaRoot
                        ? quickRoot.novaRoot.themeMode
                        : "auto"

                novaPalette:
                    quickRoot.novaRoot
                        ? quickRoot.novaRoot.novaPalette
                        : "bubblegum"

                onCycleThemeRequested: {
                    if (quickRoot.novaRoot) {
                        quickRoot.novaRoot.cycleTheme()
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
                textColor: quickRoot.novaText
                mutedColor: quickRoot.novaMuted
                controlColor: quickRoot.novaControl
                accentColor: quickRoot.novaAccent
                hairlineColor: quickRoot.novaHairline
            }

            // ====================================================
            // Focus
            // ====================================================

            FocusCard {
                textColor: quickRoot.novaText
                mutedColor: quickRoot.novaMuted
                accentColor: quickRoot.novaAccent
                hairlineColor: quickRoot.novaHairline
            }
        }

        // ========================================================
        // Volume
        // ========================================================

        VolumeSlider {
            textColor: quickRoot.novaText
            mutedColor: quickRoot.novaMuted
            accentColor: quickRoot.novaAccent
            hairlineColor: quickRoot.novaHairline
        }

        // ========================================================
        // Brightness
        // ========================================================

        BrightnessSlider {
            accentColor: quickRoot.novaAccent
            textColor: quickRoot.novaText
            mutedColor: quickRoot.novaMuted
            hairlineColor: quickRoot.novaHairline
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

                color: quickRoot.novaMuted
                font.family: quickRoot.novaRoot
                    && quickRoot.novaRoot.serifFamily !== undefined
                    ? quickRoot.novaRoot.serifFamily
                    : "serif"
                font.pixelSize: 13
            }

            Text {
                text: {
                    if (!novaRoot)
                        return ""

                    if (novaRoot.themeMode === "dark")
                        return "Sombre"

                    if (novaRoot.themeMode === "light")
                        return "Clair"

                    return "Auto"
                }

                color: quickRoot.novaSubtle
                font.pixelSize: 9
            }
        }
    }
}