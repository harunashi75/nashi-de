import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiUI
import NashiKit

Rectangle {
    id: quickRoot

    width: 360
    height: contentColumn.implicitHeight + 36

    radius: 30
    z: 200

    visible: false

    readonly property color nashiText:
        Theme.textColor

    readonly property color nashiMuted:
        Theme.mutedTextColor

    readonly property color nashiSubtle:
        Theme.subtleTextColor

    readonly property color nashiControl:
        Theme.controlColor

    readonly property color nashiBorder:
        Theme.borderColor

    readonly property color nashiHairline:
        Theme.hairlineColor

    readonly property color nashiAccent:
        Theme.accentColor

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

            duration: 150 * Theme.motionScale
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: panelTranslate
            property: "y"

            from: -6
            to: 0

            duration: 150 * Theme.motionScale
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

                text: "Contrôles"

                color: quickRoot.nashiText

                font.pixelSize: 15
                font.weight: Font.DemiBold
            }

            Text {
                text: "Nashi Center"

                color: quickRoot.nashiMuted
                font.pixelSize: 11
            }
        }

        // ========================================================
        // Grille de tuiles : toutes de la même taille
        // ========================================================

        GridLayout {
            Layout.fillWidth: true

            columns: 2
            uniformCellWidths: true

            columnSpacing: 10
            rowSpacing: 10

            NetworkCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                accentColor: quickRoot.nashiAccent
                hairlineColor: quickRoot.nashiHairline
            }

            BluetoothCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                controlColor: quickRoot.nashiControl
                accentColor: quickRoot.nashiAccent
                hairlineColor: quickRoot.nashiHairline
            }

            FocusCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                accentColor: quickRoot.nashiAccent
                hairlineColor: quickRoot.nashiHairline
            }

            AppearanceCard {
                textColor: quickRoot.nashiText
                mutedColor: quickRoot.nashiMuted
                hairlineColor: quickRoot.nashiHairline

                themeMode: Theme.themeMode

                onCycleThemeRequested: Theme.cycleTheme()
            }
        }

        // Appareils Bluetooth (seulement s'il y en a)
        BluetoothDevices {
            textColor: quickRoot.nashiText
            mutedColor: quickRoot.nashiMuted
            controlColor: quickRoot.nashiControl
            accentColor: quickRoot.nashiAccent
            hairlineColor: quickRoot.nashiHairline
        }

        // Couleur d'accent
        PaletteRow {
            textColor: quickRoot.nashiText
            mutedColor: quickRoot.nashiMuted
            hairlineColor: quickRoot.nashiHairline

            nashiPalette: Theme.nashiPalette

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
                font.family: Theme.serifFamily
                font.pixelSize: 13
            }

            Text {
                text: Theme.themeMode === "dark"
                    ? "Sombre"
                    : Theme.themeMode === "light" ? "Clair" : "Auto"

                color: quickRoot.nashiSubtle
                font.pixelSize: 9
            }
        }
    }
}