import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    Layout.fillWidth: true
    Layout.preferredHeight: 142

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property string themeMode: "auto"
    property string nashiPalette: "bubblegum"

    signal cycleThemeRequested()
    signal paletteRequested(string paletteName)

    radius: 24

    color: root.cardBase

    border.color: hairlineColor
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 13

        spacing: 10

        // ----------------------------------------------------
        // Light / Dark / Auto
        // ----------------------------------------------------

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 48

            radius: 18

            color:
                themeMouse.containsMouse
                    ? root.cardHover
                    : "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: {
                            if (root.themeMode === "dark")
                                return "Sombre"

                            if (root.themeMode === "light")
                                return "Clair"

                            return "Auto"
                        }

                        color: root.textColor

                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }

                    Text {
                        text: "Apparence"

                        color: root.mutedColor
                        font.pixelSize: 10
                    }
                }

                Text {
                    text: "›"

                    color: root.mutedColor
                    font.pixelSize: 20
                }
            }

            MouseArea {
                id: themeMouse

                anchors.fill: parent

                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: root.cycleThemeRequested()
            }
        }

        // ----------------------------------------------------
        // NDL Palettes
        // ----------------------------------------------------

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 50

            spacing: 8

            PaletteButton {
                Layout.fillWidth: true

                label: "Sakura"
                paletteName: "bubblegum"

                firstColor: "#d66fa2"
                secondColor: "#f6b9d1"

                selected:
                    root.nashiPalette === "bubblegum"

                onClicked:
                    root.paletteRequested("bubblegum")
            }

            PaletteButton {
                Layout.fillWidth: true

                label: "Menthe"
                paletteName: "mint"

                firstColor: "#4fb99c"
                secondColor: "#bfe9dc"

                selected:
                    root.nashiPalette === "mint"

                onClicked:
                    root.paletteRequested("mint")
            }

            PaletteButton {
                Layout.fillWidth: true

                label: "Ciel"
                paletteName: "sky"

                firstColor: "#6a9fe8"
                secondColor: "#bfd8f7"

                selected:
                    root.nashiPalette === "sky"

                onClicked:
                    root.paletteRequested("sky")
            }
        }
    }

    // ========================================================
    // Palette Button
    // ========================================================

    component PaletteButton: Rectangle {
        id: paletteButton

        required property string label
        required property string paletteName
        required property color firstColor
        required property color secondColor

        property bool selected: false

        signal clicked()

        Layout.preferredHeight: 46

        radius: 18

        color:
            selected
                ? Qt.rgba(
                    firstColor.r,
                    firstColor.g,
                    firstColor.b,
                    0.20
                )
                : paletteMouse.containsMouse
                    ? root.cardHover
                    : root.cardBase

        border.width:
            selected ? 2 : 1

        border.color:
            selected
                ? firstColor
                : root.hairlineColor

        Behavior on color {
            ColorAnimation {
                duration: 160
            }
        }

        // Pastille de couleur seule (le nom reste en info-bulle)
        Rectangle {
            anchors.centerIn: parent

            width: 24
            height: 24
            radius: 12

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0.0
                    color: paletteButton.secondColor
                }

                GradientStop {
                    position: 1.0
                    color: paletteButton.firstColor
                }
            }
        }

        ToolTip.visible: paletteMouse.containsMouse
        ToolTip.delay: 400
        ToolTip.text: paletteButton.label

        scale:
            paletteMouse.pressed
                ? 0.94
                : paletteMouse.containsMouse
                    ? 1.04
                    : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 160
            }
        }

        MouseArea {
            id: paletteMouse

            anchors.fill: parent

            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked:
                paletteButton.clicked()
        }
    }
}