import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiUI
import NashiKit

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    Layout.fillWidth: true
    Layout.preferredHeight: 76

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    radius: 22

    color: root.cardBase

    border.color: hairlineColor
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12

        spacing: 6

        RowLayout {
            Layout.fillWidth: true

            Text {
                id: volumeLabel

                Layout.fillWidth: true

                text: {
                    if (!AudioControl)
                        return "Volume"

                    if (AudioControl.muted)
                        return "Volume"

                    const volume = AudioControl.volume

                    if (volume === 0)
                        return "Volume"

                    if (volume < 35)
                        return "Volume"

                    if (volume < 70)
                        return "Volume"

                    return "Volume"
                }

                color:
                    volumeMuteMouse.containsMouse
                        ? root.accentColor
                        : root.textColor

                font.pixelSize: 11
                font.bold: true

                MouseArea {
                    id: volumeMuteMouse

                    anchors.fill: parent

                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: {
                        if (AudioControl) {
                            AudioControl.toggleMute()
                        }
                    }
                }
            }

            Text {
                text:
                    (AudioControl
                        ? AudioControl.volume
                        : 0) + "%"

                color: root.mutedColor

                font.pixelSize: 10
            }
        }

        NSlider {
            id: volumeSlider

            accent: root.accentColor

            Layout.fillWidth: true

            from: 0
            to: 100

            value:
                AudioControl
                    ? AudioControl.volume
                    : 0

            onMoved: {
                if (AudioControl) {
                    AudioControl.setVolume(
                        Math.round(value)
                    )
                }
            }
        }
    }
}