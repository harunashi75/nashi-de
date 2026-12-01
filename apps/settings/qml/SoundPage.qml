import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Son : volume et sourdine de la sortie par défaut (pactl, comme le
// shell : un changement ici se voit aussi dans les Contrôles).
ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Son"
        subtitle: "Volume de la sortie audio par défaut. "
            + "Les touches volume du clavier marchent aussi partout."
    }

    NCard {
        Layout.fillWidth: true
        Layout.topMargin: 8

        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            NIcon {
                name: AudioControl.muted || AudioControl.volume === 0
                    ? "audio-volume-muted-symbolic"
                    : AudioControl.volume < 34
                        ? "audio-volume-low-symbolic"
                        : AudioControl.volume < 67
                            ? "audio-volume-medium-symbolic"
                            : "audio-volume-high-symbolic"
                tint: Theme.accentTextColor
                size: 20
            }

            Text {
                Layout.fillWidth: true

                text: "Volume"
                color: Theme.textColor
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }

            Text {
                text: AudioControl.muted ? "Muet" : AudioControl.volume + " %"
                color: Theme.mutedTextColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }

        NSlider {
            Layout.fillWidth: true

            accent: Theme.accentColor
            opacity: AudioControl.muted ? 0.5 : 1

            from: 0
            to: 100
            stepSize: 1
            value: AudioControl.volume

            onMoved: AudioControl.setVolume(Math.round(value))
        }
    }

    SettingRow {
        title: "Sourdine"
        description: "Coupe la sortie audio sans changer le volume."
        iconName: "audio-volume-muted-symbolic"

        NSwitch {
            checked: AudioControl.muted
            onToggled: (value) => AudioControl.setMuted(value)
        }
    }
}
