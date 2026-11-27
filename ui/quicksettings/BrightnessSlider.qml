import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    Layout.fillWidth: true
    Layout.preferredHeight: 70

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    visible:
        DisplayControl
            ? DisplayControl.brightnessAvailable
            : false

    radius: 13

    color: Qt.rgba(0.5, 0.5, 0.5, 0.08)

    border.color: hairlineColor
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12

        spacing: 6

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true

                text: "☀️  Brightness"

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

        Slider {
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