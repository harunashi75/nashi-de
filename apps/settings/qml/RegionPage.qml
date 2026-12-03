import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    readonly property bool editLocale: RegionSettings.localeAvailable && !RegionSettings.busy
    readonly property bool editClock: RegionSettings.clockAvailable && !RegionSettings.busy
    property var clock: RegionSettings.clockText()
    property bool manual: false

    spacing: 10

    function choices(items, current) {
        return current && !items.some(item => item.id === current)
            ? [{ id: current, label: current }].concat(items) : items
    }

    Connections {
        target: RegionSettings
        function onFailed(message) {
            if (page.manual)
                clockError.show(message)
            else
                errorBanner.show(message)
        }
        function onClockSet() { page.manual = false }
        function onClockChanged() {
            page.clock = RegionSettings.clockText()
            if (RegionSettings.ntp)
                page.manual = false
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: page.clock = RegionSettings.clockText()
    }

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: RegionSettings.refreshClock()
    }

    PageHeader {
        title: "Langue, région et heure"
        subtitle: "Langue, formats, date, fuseau et synchronisation"
    }
    ErrorBanner { id: errorBanner }

    SectionLabel { text: "Langue et formats" }

    SettingsGroup {
        SettingRow {
            title: "Langue système"
            description: RegionSettings.localeAvailable ? "Le changement s’applique aux nouvelles sessions."
                : "Service de langue système indisponible."

            SettingCombo {
                Accessible.name: "Langue système"
                enabled: page.editLocale && RegionSettings.locales.length > 0
                model: page.choices(RegionSettings.locales, RegionSettings.language)
                selectedId: RegionSettings.language
                onChosen: id => RegionSettings.setLanguage(id)
            }
        }

        SettingRow {
            divider: true
            title: "Formats régionaux"
            description: "Dates, nombres, monnaie et unités."

            SettingCombo {
                Accessible.name: "Formats régionaux"
                enabled: page.editLocale
                model: [{ id: "", label: "Suivre la langue système" }]
                    .concat(RegionSettings.region === "mixed" ? [{ id: "mixed", label: "Formats personnalisés" }] : [],
                            page.choices(RegionSettings.locales, RegionSettings.region === "mixed" ? "" : RegionSettings.region))
                selectedId: RegionSettings.region
                onChosen: id => RegionSettings.setRegion(id)
            }
        }
    }

    SectionLabel { text: "Date et heure" }

    SettingsGroup {
        SettingRow {
            title: "Horloge"
            description: RegionSettings.clockAvailable ? page.clock.date + " · " + page.clock.time
                : "Service de réglage de l’heure indisponible."
        }

        SettingRow {
            divider: true
            title: "Fuseau horaire"
            description: "Recherchez une ville ou un fuseau."

            ColumnLayout {
                spacing: 4

                NTextField {
                    id: zoneQuery
                    Layout.preferredWidth: 240
                    inCard: true
                    enabled: page.editClock
                    placeholderText: "Ex. Toronto"
                    Accessible.name: "Rechercher un fuseau horaire"
                }

                SettingCombo {
                    Layout.preferredWidth: 240
                    Accessible.name: "Fuseau horaire"
                    enabled: page.editClock && count > 0
                    model: {
                        const query = zoneQuery.text.trim().toLowerCase()
                        const results = RegionSettings.zones.filter(zone =>
                            zone.label.toLowerCase().includes(query) || zone.id.toLowerCase().includes(query))
                        return page.choices(results, RegionSettings.timezone)
                    }
                    selectedId: RegionSettings.timezone
                    placeholder: "Sélectionner un fuseau"
                    onChosen: id => RegionSettings.setTimezone(id)
                }
            }
        }

        SettingRow {
            divider: true
            title: "Heure automatique"
            description: !RegionSettings.canNtp ? "Service de synchronisation indisponible."
                : !RegionSettings.ntp ? "" : RegionSettings.synchronized ? "Synchronisée" : "Synchronisation en attente"

            NSwitch {
                Accessible.name: "Heure automatique"
                enabled: page.editClock && RegionSettings.canNtp
                checked: RegionSettings.ntp
                onToggled: enabled => RegionSettings.setNtp(enabled)
            }
        }

        SettingRow {
            divider: true
            visible: RegionSettings.clockAvailable && !RegionSettings.ntp && !page.manual
            title: "Réglage manuel"

            NButton {
                text: "Modifier"
                enabled: page.editClock
                onClicked: {
                    dateField.text = page.clock.date
                    timeField.text = page.clock.time
                    page.manual = true
                    dateField.forceActiveFocus()
                }
            }
        }

        SettingRow {
            visible: page.manual
            title: "Date"
            description: "AAAA-MM-JJ"
            divider: true
            NTextField { id: dateField; width: 240; Accessible.name: "Date" }
        }

        SettingRow {
            visible: page.manual
            title: "Heure locale"
            description: "HH:MM:SS"
            divider: true
            NTextField { id: timeField; width: 240; Accessible.name: "Heure locale" }
        }

        ErrorBanner {
            id: clockError
            visible: page.manual && message !== ""
        }

        SettingRow {
            visible: page.manual
            divider: true
            title: "Modification de l’horloge système"

            RowLayout {
                NButton { text: "Annuler"; onClicked: page.manual = false }
                NButton {
                    text: "Appliquer"
                    primary: true
                    enabled: page.editClock
                    onClicked: RegionSettings.setClock(dateField.text.trim(), timeField.text.trim())
                }
            }
        }
    }
}
