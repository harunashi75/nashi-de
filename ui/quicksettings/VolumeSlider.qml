import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    Layout.fillWidth: true
    Layout.preferredHeight: 70

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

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
                id: volumeLabel

                Layout.fillWidth: true

                text: {
                    if (!AudioControl)
                        return "🔇  Volume"

                    if (AudioControl.muted)
                        return "🔇  Volume"

                    const volume = AudioControl.volume

                    if (volume === 0)
                        return "🔇  Volume"

                    if (volume < 35)
                        return "🔈  Volume"

                    if (volume < 70)
                        return "🔉  Volume"

                    return "🔊  Volume"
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

        Slider {
            id: volumeSlider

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