import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Pastille d'état système (haut à droite, comme la maquette) :
// réseau, volume. Un clic ouvre le centre de contrôle.
Rectangle {
    id: root

    property color textColor: "#33253c"
    property color mutedColor: "#705e76"
    property color glassColor: Qt.rgba(1, 1, 1, 0.74)
    property color borderColor: Qt.rgba(1, 1, 1, 0.9)
    property color accentSoftColor: Qt.rgba(0.84, 0.43, 0.64, 0.16)

    signal clicked()

    implicitWidth: row.implicitWidth + 36
    implicitHeight: 44

    radius: height / 2

    color: mouse.containsMouse ? root.accentSoftColor : root.glassColor

    border.color: root.borderColor
    border.width: 1

    Behavior on color {
        ColorAnimation {
            duration: 140 * Theme.motionScale
        }
    }

    RowLayout {
        id: row

        anchors.centerIn: parent
        spacing: 14

        // Réseau
        RowLayout {
            spacing: 7

            NIcon {
                name: NetworkControl
                      && NetworkControl.networkType === "Wired"
                    ? "network-wired-symbolic"
                    : "network-wireless-symbolic"
                tint: root.mutedColor
                size: 17
            }

            Text {
                text: {
                    if (!NetworkControl
                        || !NetworkControl.networkConnected)
                        return "Hors ligne"

                    if (NetworkControl.networkType === "Wired")
                        return "Filaire"

                    return NetworkControl.ssid !== ""
                        ? NetworkControl.ssid
                        : "Wi-Fi"
                }

                color: root.textColor
                font.pixelSize: 12
                font.weight: Font.Medium
            }
        }

        // Batterie (seulement s'il y en a une)
        RowLayout {
            visible: PowerControl && PowerControl.batteryAvailable
            spacing: 7

            NIcon {
                name: PowerControl && PowerControl.batteryCharging
                    ? "battery-full-charging-symbolic"
                    : "battery-080-symbolic"

                tint: root.mutedColor
                size: 17
            }

            Text {
                text: PowerControl && PowerControl.batteryPercent >= 0
                    ? PowerControl.batteryPercent + " %"
                    : ""

                color: root.textColor
                font.pixelSize: 12
                font.weight: Font.Medium
            }
        }

        // Volume
        RowLayout {
            spacing: 7

            NIcon {
                readonly property int volume:
                    AudioControl ? AudioControl.volume : 70

                name: volume === 0
                    ? "audio-volume-muted-symbolic"
                    : volume < 35
                        ? "audio-volume-low-symbolic"
                        : volume < 70
                            ? "audio-volume-medium-symbolic"
                            : "audio-volume-high-symbolic"

                tint: root.mutedColor
                size: 17
            }

            Text {
                text: (AudioControl ? AudioControl.volume : 0) + " %"

                color: root.textColor
                font.pixelSize: 12
                font.weight: Font.Medium
            }
        }
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: root.clicked()
    }
}
