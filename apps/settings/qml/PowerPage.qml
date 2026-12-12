import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    readonly property var profiles: [
        { id: "AC", label: qsTr("Sur secteur") },
        { id: "Battery", label: qsTr("Sur batterie") },
        { id: "LowBattery", label: qsTr("Batterie faible") }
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
        return values.map(value => ({ id: String(value), label: value === 0 ? qsTr("Jamais") : qsTr("%1 min").arg(value) }))
    }

    // Délai avant le mot de passe, en secondes (-1 = jamais demandé)
    function graceChoices(current) {
        const values = [0, 5, 30, 60, 300, 900]
        if (current > 0 && !values.includes(current)) {
            values.push(current)
            values.sort((a, b) => a - b)
        }
        const label = value => value === 0 ? qsTr("Tout de suite")
            : value % 60 === 0 ? qsTr("Après %1 min").arg(value / 60) : qsTr("Après %1 s").arg(value)
        return values.map(value => ({ id: String(value), label: label(value) }))
            .concat([{ id: "-1", label: qsTr(qsTr("Jamais")) }])
    }

    spacing: 10

    function delayLabel(seconds) {
        if (seconds === -1)
            return qsTr("Par défaut")
        if (seconds === 0)
            return qsTr("Jamais")
        return seconds % 60 === 0 ? qsTr("%1 min").arg(seconds / 60) : qsTr("%1 s").arg(seconds)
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
            { id: "-1", label: qsTr("Par défaut") },
            { id: "0", label: lid ? qsTr("Aucune action PowerDevil") : qsTr("Aucune action") }
        ]
        if (PowerControl.canSuspend || selected === 1)
            choices.push({ id: "1", label: qsTr("Mettre en veille") })
        if (PowerSettings.canHibernate || selected === 2)
            choices.push({ id: "2", label: qsTr("Hiberner") })
        if (lid) {
            choices.push({ id: "32", label: qsTr("Verrouiller la session") })
            choices.push({ id: "64", label: qsTr("Éteindre l’écran") })
        }
        choices.push({ id: "8", label: qsTr("Éteindre l’ordinateur") })
        if (!choices.some(choice => choice.id === String(selected)))
            choices.push({ id: String(selected), label: qsTr("Action configurée (%1)").arg(selected) })
        return choices
    }

    function performanceLabel(id) {
        switch (id) {
        case "power-saver": return qsTr("Économie d’énergie")
        case "balanced": return qsTr("Équilibré")
        case "performance": return qsTr("Performances")
        default: return id
        }
    }

    function performanceChoices(configured, selected) {
        const keys = PowerSettings.performanceChoices.slice()
        if (selected && !keys.includes(selected))
            keys.push(selected)
        const choices = keys.map(id => ({ id: id, label: performanceLabel(id) }))
        if (configured)
            choices.unshift({ id: "", label: qsTr("Laisser le mode actuel") })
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
        title: qsTr("Énergie")
        subtitle: qsTr("Veille, délais, capot, batterie et profils")
    }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        visible: PowerControl.batteryAvailable || !PowerSettings.available || PowerSettings.performanceChoices.length > 0

        SettingRow {
            visible: PowerControl.batteryAvailable
            title: qsTr("Batterie")
            description: PowerControl.batteryPercent >= 0
                ? PowerControl.batteryPercent + " %"
                    + (PowerControl.batteryCharging && PowerControl.batteryPercent < 100 ? qsTr(" · en charge") : "")
                : qsTr("Niveau indisponible")
            iconName: "battery-symbolic"
        }

        SettingRow {
            visible: !PowerSettings.available
            title: qsTr("Service PowerDevil indisponible")
        }

        SettingRow {
            visible: PowerSettings.performanceChoices.length > 0
            divider: PowerControl.batteryAvailable
            title: qsTr("Mode de puissance actuel")

            SettingCombo {
                Accessible.name: qsTr("Mode de puissance actuel")
                enabled: page.editingEnabled
                model: page.performanceChoices(false, PowerSettings.activePerformance)
                selectedId: PowerSettings.activePerformance
                placeholder: qsTr("Sélectionner un mode")
                onChosen: id => PowerSettings.setActivePerformance(id)
            }
        }
    }

    SectionLabel { text: qsTr("Comportement par profil") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Profil à modifier")
            description: {
                const active = page.profiles.find(profile => profile.id === PowerSettings.activeProfile)
                return active ? qsTr("Profil actif · %1").arg(active.label) : ""
            }

            SettingCombo {
                Accessible.name: qsTr("Profil à modifier")
                model: page.profiles
                selectedId: PowerSettings.editedProfile
                enabled: page.editingEnabled
                onChosen: id => PowerSettings.editProfile(id)
            }
        }

        DelayRow { title: qsTr("Atténuer l’écran après"); setting: "dim"; seconds: page.policy.dimDelay ?? -1 }
        DelayRow { title: qsTr("Éteindre l’écran après"); setting: "display"; seconds: page.policy.displayDelay ?? -1 }

        SettingRow {
            divider: true
            title: qsTr("Action après inactivité")

            SettingCombo {
                Accessible.name: qsTr("Action après inactivité")
                enabled: page.editingEnabled
                model: page.actionChoices(false, page.policy.sleepAction ?? -1)
                selectedId: String(page.policy.sleepAction ?? -1)
                onChosen: id => PowerSettings.setAction("sleep", Number(id))
            }
        }

        DelayRow {
            visible: page.policy.sleepAction !== 0
            title: qsTr("Délai avant l’action")
            setting: "sleep"
            allowNever: false
            seconds: page.policy.sleepDelay ?? -1
        }

        SettingRow {
            visible: PowerSettings.lidPresent
            divider: true
            title: qsTr("À la fermeture du capot")
            description: qsTr("La session Nashi se verrouille à la fermeture.")

            SettingCombo {
                Accessible.name: qsTr("À la fermeture du capot")
                enabled: page.editingEnabled
                model: page.actionChoices(true, page.policy.lidAction ?? -1)
                selectedId: String(page.policy.lidAction ?? -1)
                onChosen: id => PowerSettings.setAction("lid", Number(id))
            }
        }

        SettingRow {
            visible: PowerSettings.lidPresent && page.policy.lidAction !== 0
            divider: true
            title: qsTr("Ignorer l’action si un écran externe est actif")

            OrbitSwitch {
                Accessible.name: qsTr("Ignorer l’action du capot avec un écran externe")
                enabled: page.editingEnabled
                checked: page.policy.inhibitLid ?? true
                onToggled: value => PowerSettings.setInhibitLid(value)
            }
        }

        SettingRow {
            visible: PowerSettings.performanceChoices.length > 0 || !!page.policy.performance
            divider: true
            title: qsTr("Mode de puissance à l’activation du profil")

            SettingCombo {
                Accessible.name: qsTr("Mode de puissance à l’activation du profil")
                enabled: page.editingEnabled
                model: page.performanceChoices(true, page.policy.performance ?? "")
                selectedId: page.policy.performance ?? ""
                onChosen: id => PowerSettings.setConfiguredPerformance(id)
            }
        }
    }

    SectionLabel { text: qsTr("Verrouillage") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Verrouiller automatiquement")
            description: PowerControl.canLock ? qsTr("Après ce délai d’inactivité.")
                : qsTr("Service de verrouillage indisponible.")
            iconName: "preferences-desktop-screensaver-symbolic"

            SettingCombo {
                Accessible.name: qsTr("Verrouiller automatiquement")
                model: page.lockChoices(page.lock.timeout ?? 0)
                selectedId: String(page.lock.timeout ?? 0)
                onChosen: id => LockSettings.setTimeout(Number(id))
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Verrouiller à la mise en veille")
            description: qsTr("La session est verrouillée au réveil.")

            OrbitSwitch {
                Accessible.name: qsTr("Verrouiller à la mise en veille")
                checked: page.lock.lockOnResume === true
                onToggled: value => LockSettings.setLockOnResume(value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Demander le mot de passe")
            description: (page.lock.grace ?? 0) === -1
                ? qsTr("Un clic ou une touche suffit pour revenir à la session.")
                : qsTr("Juste après le verrouillage, on peut revenir sans mot de passe pendant ce délai.")

            SettingCombo {
                Accessible.name: qsTr("Demander le mot de passe")
                model: page.graceChoices(page.lock.grace ?? 0)
                selectedId: String(page.lock.grace ?? 0)
                onChosen: id => LockSettings.setGrace(Number(id))
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Fond de l’écran de verrouillage")
            description: page.lock.otherWallpaper ? qsTr("Réglé dans KDE (couleur, image du jour…).")
                : page.lock.wallpaper ? page.lock.wallpaper.split("/").pop()
                : qsTr("Fond par défaut de KDE.")

            Row {
                spacing: 8

                NButton {
                    visible: page.desktopWallpaper !== "" && page.desktopWallpaper !== page.lock.wallpaper
                    text: qsTr("Fond du bureau")
                    onClicked: LockSettings.setWallpaper(page.desktopWallpaper)
                }
                NButton {
                    text: qsTr("Image…")
                    onClicked: lockWallpaperDialog.openFor("open", "")
                }
                NButton {
                    visible: page.lock.wallpaper !== "" || page.lock.otherWallpaper === true
                    text: qsTr("Par défaut")
                    onClicked: LockSettings.setWallpaper("")
                }
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Verrouiller la session")
            iconName: "system-lock-screen-symbolic"

            NButton {
                text: qsTr("Verrouiller")
                enabled: PowerControl.canLock
                onClicked: PowerControl.lock()
            }
        }
    }

    NFileDialog {
        id: lockWallpaperDialog

        title: qsTr("Fond de l’écran de verrouillage")
        patterns: ["*.png", "*.jpg", "*.jpeg", "*.webp", "*.avif", "*.jxl"]
        onChosenUrls: urls => LockSettings.setWallpaper(urls[0])
    }
}
