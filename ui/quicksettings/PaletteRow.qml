import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Choix de la couleur d'accent : une ligne pleine largeur,
// une pastille par accent du design (Theme.accents).
Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        Theme.surfaceColor

    Layout.fillWidth: true
    Layout.preferredHeight: 64

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Theme.hairlineColor

    property string nashiPalette: "lilac"

    signal paletteRequested(string paletteName)

    radius: Theme.radiusMedium
    color: root.cardBase

    border.width: 0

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
            text: Theme.accentNames[root.nashiPalette] || ""

            color: root.mutedColor
            font.pixelSize: 11
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter

        spacing: 6

        Repeater {
            model: Object.keys(Theme.accents)

            Swatch {
                required property string modelData

                label: Theme.accentNames[modelData]
                paletteName: modelData
                swatchColor: Theme.accents[modelData]
            }
        }
    }

    component Swatch: Rectangle {
        id: swatch

        required property string label
        required property string paletteName
        required property color swatchColor

        readonly property bool selected:
            root.nashiPalette === paletteName

        width: 30
        height: 30
        radius: 15

        color: "transparent"

        border.width: selected ? 2 : 0
        border.color: Theme.textColor

        Rectangle {
            anchors.centerIn: parent

            width: 22
            height: 22
            radius: 11

            color: swatch.swatchColor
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
