import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    readonly property var profiles: [
        { id: "AC", label: "Sur secteur" },
        { id: "Battery", label: "Sur batterie" },
        { id: "LowBattery", label: "Batterie faible" }
    ]
    readonly property var policy: PowerSettings.policy
    readonly property bool editingEnabled: PowerSettings.available && !PowerSettings.busy

    spacing: 10

    function delayLabel(seconds) {
        if (seconds === -1)
            return "Par défaut"
        if (seconds === 0)
            return "Jamais"
        return seconds % 60 === 0 ? seconds / 60 + " min" : seconds + " s"
    }

    function delayChoices(seconds, allowNever) {
        const values = allowNever ? [-1, 0] : [-1]
        values.push(30, 60, 120, 180, 300, 600, 900, 1200, 1800, 3600, 7200)
        if (seconds > 0 && !values.includes(seconds)) {
            values.push(seconds)
            values.sort((a, b) => a - b)
        }
        return values.map(value => ({ id: String(value), label: delayLabel(value) }))
    }

    function actionChoices(lid, selected) {
        const choices = [
            { id: "-1", label: "Par défaut" },
            { id: "0", label: lid ? "Aucune action PowerDevil" : "Aucune action" }
        ]
        if (PowerControl.canSuspend || selected === 1)
            choices.push({ id: "1", label: "Mettre en veille" })
        if (PowerSettings.canHibernate || selected === 2)
            choices.push({ id: "2", label: "Hiberner" })
        if (lid) {
            choices.push({ id: "32", label: "Verrouiller la session" })
            choices.push({ id: "64", label: "Éteindre l’écran" })
        }
        choices.push({ id: "8", label: "Éteindre l’ordinateur" })
        if (!choices.some(choice => choice.id === String(selected)))
            choices.push({ id: String(selected), label: "Action configurée (" + selected + ")" })
        return choices
    }

    function performanceLabel(id) {
        switch (id) {
        case "power-saver": return "Économie d’énergie"
        case "balanced": return "Équilibré"
        case "performance": return "Performances"
        default: return id
        }
    }

    function performanceChoices(configured, selected) {
        const keys = PowerSettings.performanceChoices.slice()
        if (selected && !keys.includes(selected))
            keys.push(selected)
        const choices = keys.map(id => ({ id: id, label: performanceLabel(id) }))
        if (configured)
            choices.unshift({ id: "", label: "Laisser le mode actuel" })
        return choices
    }

    component DelayRow: SettingRow {
        id: delayRow
        required property int seconds
        required property string setting
        property bool allowNever: true

        divider: true
        SettingCombo {
            Accessible.name: delayRow.title
            enabled: page.editingEnabled
            model: page.delayChoices(delayRow.seconds, delayRow.allowNever)
            selectedId: String(delayRow.seconds)
            onChosen: id => PowerSettings.setDelay(delayRow.setting, Number(id))
        }
    }

    Connections {
        target: PowerSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    PageHeader {
        title: "Énergie"
        subtitle: "Veille, délais, capot, batterie et profils"
    }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        visible: PowerControl.batteryAvailable || !PowerSettings.available || PowerSettings.performanceChoices.length > 0

        SettingRow {
            visible: PowerControl.batteryAvailable
            title: "Batterie"
            description: PowerControl.batteryPercent >= 0
                ? PowerControl.batteryPercent + " %"
                    + (PowerControl.batteryCharging && PowerControl.batteryPercent < 100 ? " · en charge" : "")
                : "Niveau indisponible"
            iconName: "battery-symbolic"
        }

        SettingRow {
            visible: !PowerSettings.available
            title: "Service PowerDevil indisponible"
        }

        SettingRow {
            visible: PowerSettings.performanceChoices.length > 0
            divider: PowerControl.batteryAvailable
            title: "Mode de puissance actuel"

            SettingCombo {
                Accessible.name: "Mode de puissance actuel"
                enabled: page.editingEnabled
                model: page.performanceChoices(false, PowerSettings.activePerformance)
                selectedId: PowerSettings.activePerformance
                placeholder: "Sélectionner un mode"
                onChosen: id => PowerSettings.setActivePerformance(id)
            }
        }
    }

    SectionLabel { text: "Comportement par profil" }

    SettingsGroup {
        SettingRow {
            title: "Profil à modifier"
            description: {
                const active = page.profiles.find(profile => profile.id === PowerSettings.activeProfile)
                return active ? "Profil actif · " + active.label : ""
            }

            SettingCombo {
                Accessible.name: "Profil à modifier"
                model: page.profiles
                selectedId: PowerSettings.editedProfile
                enabled: page.editingEnabled
                onChosen: id => PowerSettings.editProfile(id)
            }
        }

        DelayRow { title: "Atténuer l’écran après"; setting: "dim"; seconds: page.policy.dimDelay ?? -1 }
        DelayRow { title: "Éteindre l’écran après"; setting: "display"; seconds: page.policy.displayDelay ?? -1 }

        SettingRow {
            divider: true
            title: "Action après inactivité"

            SettingCombo {
                Accessible.name: "Action après inactivité"
                enabled: page.editingEnabled
                model: page.actionChoices(false, page.policy.sleepAction ?? -1)
                selectedId: String(page.policy.sleepAction ?? -1)
                onChosen: id => PowerSettings.setAction("sleep", Number(id))
            }
        }

        DelayRow {
            visible: page.policy.sleepAction !== 0
            title: "Délai avant l’action"
            setting: "sleep"
            allowNever: false
            seconds: page.policy.sleepDelay ?? -1
        }

        SettingRow {
            visible: PowerSettings.lidPresent
            divider: true
            title: "À la fermeture du capot"
            description: "La session Nashi se verrouille à la fermeture."

            SettingCombo {
                Accessible.name: "À la fermeture du capot"
                enabled: page.editingEnabled
                model: page.actionChoices(true, page.policy.lidAction ?? -1)
                selectedId: String(page.policy.lidAction ?? -1)
                onChosen: id => PowerSettings.setAction("lid", Number(id))
            }
        }

        SettingRow {
            visible: PowerSettings.lidPresent && page.policy.lidAction !== 0
            divider: true
            title: "Ignorer l’action si un écran externe est actif"

            NSwitch {
                Accessible.name: "Ignorer l’action du capot avec un écran externe"
                enabled: page.editingEnabled
                checked: page.policy.inhibitLid ?? true
                onToggled: value => PowerSettings.setInhibitLid(value)
            }
        }

        SettingRow {
            visible: PowerSettings.performanceChoices.length > 0 || !!page.policy.performance
            divider: true
            title: "Mode de puissance à l’activation du profil"

            SettingCombo {
                Accessible.name: "Mode de puissance à l’activation du profil"
                enabled: page.editingEnabled
                model: page.performanceChoices(true, page.policy.performance ?? "")
                selectedId: page.policy.performance ?? ""
                onChosen: id => PowerSettings.setConfiguredPerformance(id)
            }
        }
    }

    SectionLabel { text: "Verrouillage" }

    SettingsGroup {
        SettingRow {
            title: "Verrouillage automatique"
            description: PowerControl.canLock
                ? "Délai d’inactivité et verrouillage avant la veille."
                : "Service de verrouillage indisponible."
            iconName: "preferences-desktop-screensaver-symbolic"

            NButton {
                text: "Configurer"
                enabled: PowerControl.canLock
                onClicked: {
                    if (!PowerControl.openLockSettings())
                        errorBanner.show("Impossible d’ouvrir les réglages de verrouillage de KDE.")
                }
            }
        }

        SettingRow {
            divider: true
            title: "Verrouiller la session"
            iconName: "system-lock-screen-symbolic"

            NButton {
                text: "Verrouiller"
                enabled: PowerControl.canLock
                onClicked: PowerControl.lock()
            }
        }
    }
}
