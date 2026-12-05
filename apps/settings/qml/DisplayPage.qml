import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    property int selectedOutput: -1
    readonly property var outputs: ScreenSettings.outputs
    readonly property var output: outputs.find(candidate => candidate.id === selectedOutput)
        ?? outputs.find(candidate => candidate.primary) ?? outputs[0] ?? ({})
    readonly property int enabledCount: outputs.filter(candidate => candidate.enabled).length
    readonly property bool editable: !ScreenSettings.busy && !ScreenSettings.preview
    readonly property var scaleChoices: {
        const scales = []
        for (let value = 75; value <= 200; value += 5)
            scales.push(value)
        scales.push(225, 250, 275, 300, 350, 400)
        const current = Math.round((output.scale ?? 1) * 1000) / 10
        if (!scales.includes(current)) {
            scales.push(current)
            scales.sort((a, b) => a - b)
        }
        return scales.map(percent => ({ id: String(percent), label: percent + " %" }))
    }

    spacing: 10
    Component.onCompleted: ScreenSettings.refresh()

    Connections {
        target: ScreenSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    RowLayout {
        Layout.fillWidth: true
        PageHeader {
            title: "Affichage"
            subtitle: "Résolution, échelle, écrans, luminosité, veilleuse"
        }

        Button {
            visible: ScreenSettings.dirty
            text: "Annuler"
            enabled: page.editable && ScreenSettings.dirty
            palette.button: Theme.surfaceColor
            palette.buttonText: Theme.textColor
            onClicked: ScreenSettings.reset()
        }

        Button {
            visible: ScreenSettings.dirty || ScreenSettings.busy
            text: ScreenSettings.busy ? "Application…" : "Appliquer"
            enabled: page.editable && ScreenSettings.dirty
            highlighted: true
            palette.highlight: Theme.accentColor
            palette.highlightedText: Theme.inkColor
            onClicked: ScreenSettings.apply()
        }
    }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        visible: page.outputs.length === 0
        SettingRow {
            title: !ScreenSettings.ready ? "Recherche des écrans…"
                : ScreenSettings.available ? "Aucun écran détecté" : "KScreen est indisponible"

            NButton {
                visible: ScreenSettings.ready
                text: "Réessayer"
                onClicked: ScreenSettings.refresh()
            }
        }
    }

    ScreenArrangement {
        visible: page.enabledCount > 0
        outputs: page.outputs
        selectedId: page.output.id ?? -1
        editable: page.editable
        onSelected: id => page.selectedOutput = id
    }

    Text {
        visible: page.enabledCount > 1
        text: "Glissez les écrans pour les disposer. Les flèches déplacent l’écran sélectionné."
        color: Theme.mutedTextColor
        font.pixelSize: 12
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
    }

    SettingsGroup {
        visible: page.outputs.length > 0

        SettingRow {
            title: "Écran"
            description: page.output.primary ? "Écran principal" : ""

            SettingCombo {
                Accessible.name: "Écran à régler"
                model: page.outputs.map(output => ({ id: String(output.id), label: output.label }))
                selectedId: page.output.id === undefined ? "" : String(page.output.id)
                visible: page.outputs.length > 1
                enabled: page.editable
                onChosen: id => page.selectedOutput = Number(id)
            }

            Text {
                visible: page.outputs.length === 1
                width: 240
                text: page.output.label ?? ""
                elide: Text.ElideRight
                color: Theme.textColor
                font.pixelSize: 13
            }
        }

        SettingRow {
            visible: page.outputs.length > 1
            divider: true
            title: "Écran actif"

            NSwitch {
                Accessible.name: "Écran actif"
                enabled: page.editable && (!page.output.enabled || (page.output.canDisable === true && page.enabledCount > 1))
                checked: page.output.enabled ?? false
                onToggled: enabled => ScreenSettings.setEnabled(page.output.id, enabled)
            }
        }

        SettingRow {
            visible: page.output.enabled === true && page.enabledCount > 1 && !page.output.primary
            divider: true
            title: "Écran principal"

            NButton {
                text: "Définir comme principal"
                enabled: page.editable
                onClicked: ScreenSettings.setPrimary(page.output.id)
            }
        }

        SettingRow {
            visible: page.output.enabled === true
            divider: true
            title: "Résolution et fréquence"

            SettingCombo {
                Accessible.name: "Résolution et fréquence de rafraîchissement"
                model: page.output.modes ?? []
                selectedId: page.output.mode ?? ""
                enabled: page.editable && count > 1
                onChosen: id => ScreenSettings.setMode(page.output.id, id)
            }
        }

        SettingRow {
            visible: page.output.enabled === true
            divider: true
            title: "Mise à l’échelle"

            SettingCombo {
                Accessible.name: "Mise à l’échelle"
                model: page.scaleChoices
                selectedId: String(Math.round((page.output.scale ?? 1) * 1000) / 10)
                enabled: page.editable
                onChosen: id => ScreenSettings.setScale(page.output.id, Number(id) / 100)
            }
        }
    }

    SectionLabel {
        visible: page.enabledCount > 1
        text: "Plusieurs écrans"
    }

    SettingsGroup {
        visible: page.enabledCount > 1

        SettingRow {
            title: "Barre et dock sur tous les écrans"
            description: ThemeManager.allScreens
                ? "Chaque écran a sa barre et son dock ; les panneaux s'ouvrent sur l'écran utilisé"
                : "Barre et dock sur l'écran principal seulement ; le fond d'écran reste sur tous les écrans"

            NSwitch {
                Accessible.name: "Barre et dock sur tous les écrans"
                checked: ThemeManager.allScreens
                onToggled: value => ThemeManager.allScreens = value
            }
        }
    }

    SectionLabel { text: "Luminosité" }

    SettingsGroup {
        SettingRow {
            title: DisplayControl.brightnessAvailable ? "Luminosité" : "Luminosité non réglable"
            description: DisplayControl.brightnessAvailable ? DisplayControl.brightness + " %"
                : "Utilisez les commandes de l’écran."

            NSlider {
                width: 190
                visible: DisplayControl.brightnessAvailable
                Accessible.name: "Luminosité"
                from: 1
                to: 100
                stepSize: 1
                value: DisplayControl.brightness
                onMoved: DisplayControl.setBrightness(Math.round(value))
            }
        }
    }

    SectionLabel { text: "Veilleuse" }

    SettingsGroup {
        id: nightLight

        // Toutes les demi-heures, pour les horaires personnalisés
        readonly property var times: {
            const list = []
            for (let minutes = 0; minutes < 24 * 60; minutes += 30) {
                const label = String(Math.floor(minutes / 60)).padStart(2, "0") + ":" + String(minutes % 60).padStart(2, "0")
                list.push({ id: label, label: label })
            }
            return list
        }
        function withTime(time) {
            return times.some(entry => entry.id === time) ? times
                : times.concat([{ id: time, label: time }]).sort((a, b) => a.id.localeCompare(b.id))
        }

        SettingRow {
            title: "Veilleuse"
            description: !NightLightSettings.available ? "Indisponible : KWin ne la propose pas ici."
                : !NightLightSettings.active ? "Des couleurs plus chaudes le soir, pour reposer les yeux."
                : NightLightSettings.running ? "Active en ce moment · " + NightLightSettings.currentTemperature + " K"
                : NightLightSettings.mode === "Times" ? "En attente jusqu’à " + NightLightSettings.eveningBegin
                : "En attente du coucher du soleil"

            NSwitch {
                Accessible.name: "Veilleuse"
                enabled: NightLightSettings.available
                checked: NightLightSettings.active
                onToggled: value => NightLightSettings.setActive(value)
            }
        }

        SettingRow {
            visible: NightLightSettings.active
            divider: true
            title: "Quand"

            SettingCombo {
                Accessible.name: "Quand activer la veilleuse"
                model: [
                    { id: "Automatic", label: "Du coucher au lever du soleil" },
                    { id: "Times", label: "Horaires personnalisés" },
                    { id: "Constant", label: "Toujours" }
                ]
                selectedId: NightLightSettings.mode
                onChosen: id => NightLightSettings.setMode(id)
            }
        }

        SettingRow {
            visible: NightLightSettings.active && NightLightSettings.mode === "Times"
            divider: true
            title: "De"
            description: "Début de la soirée"

            SettingCombo {
                width: 110
                Accessible.name: "Heure de début"
                model: nightLight.withTime(NightLightSettings.eveningBegin)
                selectedId: NightLightSettings.eveningBegin
                onChosen: id => NightLightSettings.setEveningBegin(id)
            }
        }

        SettingRow {
            visible: NightLightSettings.active && NightLightSettings.mode === "Times"
            divider: true
            title: "À"
            description: "Retour aux couleurs normales"

            SettingCombo {
                width: 110
                Accessible.name: "Heure de fin"
                model: nightLight.withTime(NightLightSettings.morningBegin)
                selectedId: NightLightSettings.morningBegin
                onChosen: id => NightLightSettings.setMorningBegin(id)
            }
        }

        SettingRow {
            visible: NightLightSettings.active
            divider: true
            title: "Température"
            description: "Plus la valeur est basse, plus la lumière est chaude."

            SettingSlider {
                // Valeur sous le doigt : « value » ne change qu'au relâchement
                readonly property int shown: Math.round((from + visualPosition * (to - from)) / 100) * 100

                width: 230
                Accessible.name: "Température de la veilleuse"
                from: 1500
                to: 6000
                stepSize: 100
                savedValue: NightLightSettings.temperature
                valueText: shown + " K"
                // Aperçu sur l'écran tant que le curseur est tenu
                onPressedChanged: pressed ? NightLightSettings.preview(shown) : NightLightSettings.stopPreview()
                onShownChanged: if (pressed) NightLightSettings.preview(shown)
                onCommitted: value => NightLightSettings.setTemperature(value)
            }
        }
    }
}
