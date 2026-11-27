import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    Layout.fillWidth: true
    Layout.preferredHeight: 142

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property string themeMode: "auto"
    property string novaPalette: "bubblegum"

    signal cycleThemeRequested()
    signal paletteRequested(string paletteName)

    radius: 18

    color: Qt.rgba(0.5, 0.5, 0.5, 0.08)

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

            radius: 12

            color:
                themeMouse.containsMouse
                    ? Qt.rgba(0.5, 0.5, 0.5, 0.13)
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
                                return "🌙  Dark"

                            if (root.themeMode === "light")
                                return "☀️  Light"

                            return "🌓  Auto"
                        }

                        color: root.textColor

                        font.pixelSize: 14
                        font.bold: true
                    }

                    Text {
                        text: "Appearance"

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

                label: "🌸"
                paletteName: "bubblegum"

                firstColor: "#ff85a1"
                secondColor: "#ffd166"

                selected:
                    root.novaPalette === "bubblegum"

                onClicked:
                    root.paletteRequested("bubblegum")
            }

            PaletteButton {
                Layout.fillWidth: true

                label: "🌿"
                paletteName: "mint"

                firstColor: "#35c7a2"
                secondColor: "#a8e6cf"

                selected:
                    root.novaPalette === "mint"

                onClicked:
                    root.paletteRequested("mint")
            }

            PaletteButton {
                Layout.fillWidth: true

                label: "🩵"
                paletteName: "sky"

                firstColor: "#49bfe8"
                secondColor: "#91ddff"

                selected:
                    root.novaPalette === "sky"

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

        radius: 12

        color:
            selected
                ? Qt.rgba(
                    firstColor.r,
                    firstColor.g,
                    firstColor.b,
                    0.20
                )
                : paletteMouse.containsMouse
                    ? Qt.rgba(0.5, 0.5, 0.5, 0.13)
                    : Qt.rgba(0.5, 0.5, 0.5, 0.06)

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

        Row {
            anchors.centerIn: parent

            spacing: 6

            Rectangle {
                width: 18
                height: 18

                radius: 9

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0.0
                        color: paletteButton.firstColor
                    }

                    GradientStop {
                        position: 1.0
                        color: paletteButton.secondColor
                    }
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter

                text: paletteButton.label

                font.pixelSize: 15
            }
        }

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