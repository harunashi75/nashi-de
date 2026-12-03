import QtQuick
import QtQuick.Layouts
import NashiSettings

ColumnLayout {
    spacing: 10

    Connections {
        target: AudioSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    PageHeader {
        title: "Son"
        subtitle: "Sorties, entrées, micro et volume"
    }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        visible: !AudioSettings.available
        SettingRow {
            title: AudioSettings.ready ? "Service audio indisponible" : "Recherche des périphériques audio…"
        }
    }

    AudioDirection {
        Layout.fillWidth: true
        visible: AudioSettings.available
        input: false
    }

    AudioDirection {
        Layout.fillWidth: true
        visible: AudioSettings.available
        input: true
    }
}
