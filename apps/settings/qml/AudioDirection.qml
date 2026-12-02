import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    id: section

    required property bool input
    readonly property var audioState: input ? AudioSettings.input : AudioSettings.output
    readonly property bool hasDevices: (audioState.devices?.length ?? 0) > 0
    readonly property int portCount: audioState.ports?.length ?? 0
    readonly property bool hasDefault: !!audioState.activeDevice
    readonly property string deviceTitle: input ? "Entrée par défaut" : "Sortie par défaut"
    readonly property string volumeTitle: input ? "Volume du micro" : "Volume de sortie"
    readonly property string muteTitle: input ? "Couper le micro" : "Couper le son"

    spacing: 6

    SectionLabel { text: section.input ? "Entrée" : "Sortie" }

    SettingsGroup {
        SettingRow {
            title: section.hasDevices ? section.deviceTitle
                : section.input ? "Aucun périphérique d’entrée" : "Aucun périphérique de sortie"

            SettingCombo {
                visible: section.hasDevices
                enabled: !AudioSettings.busy
                Accessible.name: section.deviceTitle
                model: section.audioState.devices ?? []
                selectedId: section.audioState.activeDevice ?? ""
                placeholder: "Sélectionner un périphérique"
                onChosen: id => AudioSettings.selectDevice(section.input, id)
            }
        }

        SettingRow {
            visible: section.portCount > 1 || (section.portCount === 1 && !section.audioState.activePort)
            divider: true
            title: "Connecteur"

            SettingCombo {
                enabled: !AudioSettings.busy
                Accessible.name: section.input ? "Connecteur d’entrée" : "Connecteur de sortie"
                model: section.audioState.ports ?? []
                selectedId: section.audioState.activePort ?? ""
                placeholder: "Sélectionner un connecteur"
                onChosen: id => AudioSettings.selectPort(section.input, id)
            }
        }

        SettingRow {
            visible: section.hasDefault
            divider: true
            title: section.volumeTitle
            description: Math.round(volumeSlider.pressed
                ? volumeSlider.valueAt(volumeSlider.position) : volumeSlider.savedValue) + " %"

            SettingSlider {
                id: volumeSlider
                width: 190
                enabled: !AudioSettings.busy
                Accessible.name: section.volumeTitle
                from: 0
                to: 100
                stepSize: 1
                savedValue: section.audioState.volume ?? 0
                onCommitted: value => AudioSettings.setVolume(section.input, Math.round(value))
            }
        }

        SettingRow {
            visible: section.hasDefault
            divider: true
            title: section.muteTitle

            NSwitch {
                enabled: !AudioSettings.busy
                Accessible.name: section.muteTitle
                checked: section.audioState.muted ?? false
                onToggled: muted => AudioSettings.setMuted(section.input, muted)
            }
        }
    }
}
