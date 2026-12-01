import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiUI
import NashiKit

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        Theme.surfaceColor
    readonly property color cardHover:
        Theme.surfaceHoverColor

    Layout.fillWidth: true
    Layout.preferredHeight: 76

    property color textColor: "#f5f7fa"
    property color accentColor: "#d66fa2"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Theme.hairlineColor

    visible:
        DisplayControl
            ? DisplayControl.brightnessAvailable
            : false

    radius: Theme.radiusMedium

    color: root.cardBase

    border.width: 0

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12

        spacing: 6

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true

                text: "Luminosité"

                color: root.textColor

                font.pixelSize: 11
                font.bold: true
            }

            Text {
                text:
                    DisplayControl
                        ? DisplayControl.brightness + "%"
                        : ""

                color: root.mutedColor

                font.pixelSize: 10
            }
        }

        NSlider {
            accent: root.accentColor
            id: brightnessSlider

            Layout.fillWidth: true

            from: 0
            to: 100

            value:
                DisplayControl
                    ? DisplayControl.brightness
                    : 0

            onMoved: {
                if (DisplayControl) {
                    DisplayControl.setBrightness(
                        Math.round(value)
                    )
                }
            }
        }
    }
}