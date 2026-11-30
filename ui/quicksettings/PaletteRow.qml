import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Choix de la couleur d'accent : une ligne pleine largeur,
// avec trois pastilles.
Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)

    Layout.fillWidth: true
    Layout.preferredHeight: 64

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    property string nashiPalette: "bubblegum"

    signal paletteRequested(string paletteName)

    radius: 22
    color: root.cardBase

    border.color: hairlineColor
    border.width: 1

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.verticalCenter

        spacing: 4

        Text {
            text: "Couleur"

            color: root.textColor

            font.pixelSize: 14
            font.weight: Font.DemiBold
        }

        Text {
            text: root.nashiPalette === "mint"
                ? "Menthe"
                : root.nashiPalette === "sky"
                    ? "Ciel"
                    : "Sakura"

            color: root.mutedColor
            font.pixelSize: 11
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter

        spacing: 10

        Swatch {
            label: "Sakura"
            paletteName: "bubblegum"
            firstColor: "#d66fa2"
            secondColor: "#f6b9d1"
        }

        Swatch {
            label: "Menthe"
            paletteName: "mint"
            firstColor: "#4fb99c"
            secondColor: "#bfe9dc"
        }

        Swatch {
            label: "Ciel"
            paletteName: "sky"
            firstColor: "#6a9fe8"
            secondColor: "#bfd8f7"
        }
    }

    component Swatch: Rectangle {
        id: swatch

        required property string label
        required property string paletteName
        required property color firstColor
        required property color secondColor

        readonly property bool selected:
            root.nashiPalette === paletteName

        width: 36
        height: 36
        radius: 18

        color: "transparent"

        border.width: selected ? 2 : 0
        border.color: firstColor

        Rectangle {
            anchors.centerIn: parent

            width: 26
            height: 26
            radius: 13

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0
                    color: swatch.secondColor
                }

                GradientStop {
                    position: 1
                    color: swatch.firstColor
                }
            }
        }

        scale: swatchMouse.pressed
            ? 0.92
            : swatchMouse.containsMouse ? 1.08 : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 140 * Theme.motionScale
            }
        }

        ToolTip.visible: swatchMouse.containsMouse
        ToolTip.delay: 400
        ToolTip.text: swatch.label

        MouseArea {
            id: swatchMouse

            anchors.fill: parent

            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: root.paletteRequested(swatch.paletteName)
        }
    }
}
