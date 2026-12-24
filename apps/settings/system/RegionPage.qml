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
        title: qsTr("Langue, région et heure")
        subtitle: qsTr("Langue, formats, date, fuseau et synchronisation")
    }
    ErrorBanner { id: errorBanner }

    SectionLabel { text: qsTr("Langue et formats") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Langue de Nashi")
            description: qsTr("Les fenêtres de Nashi changent tout de suite ; le reste du système garde sa langue.")

            SettingCombo {
                Accessible.name: qsTr("Langue de Nashi")
                model: RegionSettings.nashiLanguages
                selectedId: RegionSettings.nashiLanguage
                onChosen: id => RegionSettings.setNashiLanguage(id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Langue système")
            description: RegionSettings.localeAvailable ? qsTr("Le changement s’applique aux nouvelles sessions.")
                : qsTr("Service de langue système indisponible.")

            SettingCombo {
                Accessible.name: qsTr("Langue système")
                enabled: page.editLocale && RegionSettings.locales.length > 0
                model: page.choices(RegionSettings.locales, RegionSettings.language)
                selectedId: RegionSettings.language
                onChosen: id => RegionSettings.setLanguage(id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Formats régionaux")
            description: qsTr("Dates, nombres, monnaie et unités.")

            SettingCombo {
                Accessible.name: qsTr("Formats régionaux")
                enabled: page.editLocale
                model: [{ id: "", label: qsTr("Suivre la langue système") }]
                    .concat(RegionSettings.region === "mixed" ? [{ id: "mixed", label: qsTr("Formats personnalisés") }] : [],
                            page.choices(RegionSettings.locales, RegionSettings.region === "mixed" ? "" : RegionSettings.region))
                selectedId: RegionSettings.region
                onChosen: id => RegionSettings.setRegion(id)
            }
        }
    }

    SectionLabel { text: qsTr("Date et heure") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Horloge")
            description: RegionSettings.clockAvailable ? page.clock.date + " · " + page.clock.time
                : qsTr("Service de réglage de l’heure indisponible.")
        }

        SettingRow {
            divider: true
            title: qsTr("Fuseau horaire")
            description: qsTr("Recherchez une ville ou un fuseau.")

            ColumnLayout {
                spacing: 4

                NTextField {
                    id: zoneQuery
                    Layout.preferredWidth: 240
                    inCard: true
                    enabled: page.editClock
                    placeholderText: qsTr("Ex. Toronto")
                    Accessible.name: qsTr("Rechercher un fuseau horaire")
                }

                SettingCombo {
                    Layout.preferredWidth: 240
                    Accessible.name: qsTr("Fuseau horaire")
                    enabled: page.editClock && count > 0
                    model: {
                        const query = zoneQuery.text.trim().toLowerCase()
                        const results = RegionSettings.zones.filter(zone =>
                            zone.label.toLowerCase().includes(query) || zone.id.toLowerCase().includes(query))
                        return page.choices(results, RegionSettings.timezone)
                    }
                    selectedId: RegionSettings.timezone
                    placeholder: qsTr("Sélectionner un fuseau")
                    onChosen: id => RegionSettings.setTimezone(id)
                }
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Heure automatique")
            description: !RegionSettings.canNtp ? qsTr("Service de synchronisation indisponible.")
                : !RegionSettings.ntp ? "" : RegionSettings.synchronized ? qsTr("Synchronisée") : qsTr("Synchronisation en attente")

            NSwitch {
                Accessible.name: qsTr("Heure automatique")
                enabled: page.editClock && RegionSettings.canNtp
                checked: RegionSettings.ntp
                onToggled: enabled => RegionSettings.setNtp(enabled)
            }
        }

        SettingRow {
            divider: true
            visible: RegionSettings.clockAvailable && !RegionSettings.ntp && !page.manual
            title: qsTr("Réglage manuel")

            NButton {
                text: qsTr("Modifier")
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
            title: qsTr("Date")
            description: qsTr("AAAA-MM-JJ")
            divider: true
            NTextField { id: dateField; width: 240; Accessible.name: qsTr("Date") }
        }

        SettingRow {
            visible: page.manual
            title: qsTr("Heure locale")
            description: qsTr("HH:MM:SS")
            divider: true
            NTextField { id: timeField; width: 240; Accessible.name: qsTr("Heure locale") }
        }

        ErrorBanner {
            id: clockError
            visible: page.manual && message !== ""
        }

        SettingRow {
            visible: page.manual
            divider: true
            title: qsTr("Modification de l’horloge système")

            RowLayout {
                NButton { text: qsTr("Annuler"); onClicked: page.manual = false }
                NButton {
                    text: qsTr("Appliquer")
                    primary: true
                    enabled: page.editClock
                    onClicked: RegionSettings.setClock(dateField.text.trim(), timeField.text.trim())
                }
            }
        }
    }
}
