import QtQuick
import QtQuick.Dialogs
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
    readonly property var lock: LockSettings.options
    // Fond du bureau Nashi, s'il s'agit d'une image
    readonly property string desktopWallpaper: /\.(png|jpe?g|webp|avif|jxl)$/i.test(ThemeManager.wallpaper)
        ? ThemeManager.wallpaper : ""

    // Délai avant le verrouillage, en minutes (0 = jamais)
    function lockChoices(current) {
        const values = [0, 1, 2, 5, 10, 15, 30, 60]
        if (current > 0 && !values.includes(current)) {
            values.push(current)
            values.sort((a, b) => a - b)
        }
        return values.map(value => ({ id: String(value), label: value === 0 ? "Jamais" : value + " min" }))
    }

    // Délai avant le mot de passe, en secondes (-1 = jamais demandé)
    function graceChoices(current) {
        const values = [0, 5, 30, 60, 300, 900]
        if (current > 0 && !values.includes(current)) {
            values.push(current)
            values.sort((a, b) => a - b)
        }
        const label = value => value === 0 ? "Tout de suite"
            : value % 60 === 0 ? "Après " + value / 60 + " min" : "Après " + value + " s"
        return values.map(value => ({ id: String(value), label: label(value) }))
            .concat([{ id: "-1", label: "Jamais" }])
    }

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
            title: "Verrouiller automatiquement"
            description: PowerControl.canLock ? "Après ce délai d’inactivité."
                : "Service de verrouillage indisponible."
            iconName: "preferences-desktop-screensaver-symbolic"

            SettingCombo {
                Accessible.name: "Verrouiller automatiquement"
                model: page.lockChoices(page.lock.timeout ?? 0)
                selectedId: String(page.lock.timeout ?? 0)
                onChosen: id => LockSettings.setTimeout(Number(id))
            }
        }

        SettingRow {
            divider: true
            title: "Verrouiller à la mise en veille"
            description: "La session est verrouillée au réveil."

            NSwitch {
                Accessible.name: "Verrouiller à la mise en veille"
                checked: page.lock.lockOnResume === true
                onToggled: value => LockSettings.setLockOnResume(value)
            }
        }

        SettingRow {
            divider: true
            title: "Demander le mot de passe"
            description: (page.lock.grace ?? 0) === -1
                ? "Un clic ou une touche suffit pour revenir à la session."
                : "Juste après le verrouillage, on peut revenir sans mot de passe pendant ce délai."

            SettingCombo {
                Accessible.name: "Demander le mot de passe"
                model: page.graceChoices(page.lock.grace ?? 0)
                selectedId: String(page.lock.grace ?? 0)
                onChosen: id => LockSettings.setGrace(Number(id))
            }
        }

        SettingRow {
            divider: true
            title: "Fond de l’écran de verrouillage"
            description: page.lock.otherWallpaper ? "Réglé dans KDE (couleur, image du jour…)."
                : page.lock.wallpaper ? page.lock.wallpaper.split("/").pop()
                : "Fond par défaut de KDE."

            Row {
                spacing: 8

                NButton {
                    visible: page.desktopWallpaper !== "" && page.desktopWallpaper !== page.lock.wallpaper
                    text: "Fond du bureau"
                    onClicked: LockSettings.setWallpaper(page.desktopWallpaper)
                }
                NButton {
                    text: "Image…"
                    onClicked: lockWallpaperDialog.open()
                }
                NButton {
                    visible: page.lock.wallpaper !== "" || page.lock.otherWallpaper === true
                    text: "Par défaut"
                    onClicked: LockSettings.setWallpaper("")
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

    FileDialog {
        id: lockWallpaperDialog

        title: "Fond de l’écran de verrouillage"
        nameFilters: [ "Images (*.png *.jpg *.jpeg *.webp *.avif *.jxl)" ]
        onAccepted: LockSettings.setWallpaper(selectedFile)
    }
}
