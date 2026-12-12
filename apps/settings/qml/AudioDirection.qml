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
    readonly property string deviceTitle: input ? qsTr("Entrée par défaut") : qsTr("Sortie par défaut")
    readonly property string volumeTitle: input ? qsTr("Volume du micro") : qsTr("Volume de sortie")
    readonly property string muteTitle: input ? qsTr("Couper le micro") : qsTr("Couper le son")

    spacing: 6

    SectionLabel { text: section.input ? qsTr("Entrée") : qsTr("Sortie") }

    SettingsGroup {
        SettingRow {
            title: section.hasDevices ? section.deviceTitle
                : section.input ? qsTr("Aucun périphérique d’entrée") : qsTr("Aucun périphérique de sortie")

            SettingCombo {
                visible: section.hasDevices
                enabled: !AudioSettings.busy
                Accessible.name: section.deviceTitle
                model: section.audioState.devices ?? []
                selectedId: section.audioState.activeDevice ?? ""
                placeholder: qsTr("Sélectionner un périphérique")
                onChosen: id => AudioSettings.selectDevice(section.input, id)
            }
        }

        SettingRow {
            visible: section.portCount > 1 || (section.portCount === 1 && !section.audioState.activePort)
            divider: true
            title: qsTr("Connecteur")

            SettingCombo {
                enabled: !AudioSettings.busy
                Accessible.name: section.input ? qsTr("Connecteur d’entrée") : qsTr("Connecteur de sortie")
                model: section.audioState.ports ?? []
                selectedId: section.audioState.activePort ?? ""
                placeholder: qsTr("Sélectionner un connecteur")
                onChosen: id => AudioSettings.selectPort(section.input, id)
            }
        }

        SettingRow {
            visible: section.hasDefault
            divider: true
            title: section.volumeTitle

            SettingSlider {
                id: volumeSlider
                width: 230
                valueText: Math.round(pressed ? valueAt(position) : savedValue) + " %"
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

            OrbitSwitch {
                enabled: !AudioSettings.busy
                Accessible.name: section.muteTitle
                checked: section.audioState.muted ?? false
                onToggled: muted => AudioSettings.setMuted(section.input, muted)
            }
        }
    }
}
