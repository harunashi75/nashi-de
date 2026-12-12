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
            title: qsTr("Affichage")
            subtitle: qsTr("Résolution, échelle, écrans, luminosité, veilleuse")
        }

        Button {
            visible: ScreenSettings.dirty
            text: qsTr("Annuler")
            enabled: page.editable && ScreenSettings.dirty
            palette.button: Theme.surfaceColor
            palette.buttonText: Theme.textColor
            onClicked: ScreenSettings.reset()
        }

        Button {
            visible: ScreenSettings.dirty || ScreenSettings.busy
            text: ScreenSettings.busy ? qsTr("Application…") : qsTr("Appliquer")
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
            title: !ScreenSettings.ready ? qsTr("Recherche des écrans…")
                : ScreenSettings.available ? qsTr("Aucun écran détecté") : qsTr("KScreen est indisponible")

            NButton {
                visible: ScreenSettings.ready
                text: qsTr("Réessayer")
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
        text: qsTr("Glissez les écrans pour les disposer. Les flèches déplacent l’écran sélectionné.")
        color: Theme.mutedTextColor
        font.pixelSize: 12
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
    }

    SettingsGroup {
        visible: page.outputs.length > 0

        SettingRow {
            title: qsTr("Écran")
            description: page.output.primary ? qsTr("Écran principal") : ""

            SettingCombo {
                Accessible.name: qsTr("Écran à régler")
                model: page.outputs.map(output => ({ id: String(output.id), label: output.label }))
                selectedId: page.output.id === undefined ? "" : String(page.output.id)
                visible: page.outputs.length > 1
                enabled: page.editable
                onChosen: id => page.selectedOutput = Number(id)
            }

            Text {
                visible: page.outputs.length === 1
                width: 240
                height: 38
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignRight
                text: page.output.label ?? ""
                elide: Text.ElideRight
                color: Theme.textColor
                font.pixelSize: 13
            }
        }

        SettingRow {
            visible: page.outputs.length > 1
            divider: true
            title: qsTr("Écran actif")

            OrbitSwitch {
                Accessible.name: qsTr("Écran actif")
                enabled: page.editable && (!page.output.enabled || (page.output.canDisable === true && page.enabledCount > 1))
                checked: page.output.enabled ?? false
                onToggled: enabled => ScreenSettings.setEnabled(page.output.id, enabled)
            }
        }

        SettingRow {
            visible: page.output.enabled === true && page.enabledCount > 1 && !page.output.primary
            divider: true
            title: qsTr("Écran principal")

            NButton {
                text: qsTr("Définir comme principal")
                enabled: page.editable
                onClicked: ScreenSettings.setPrimary(page.output.id)
            }
        }

        SettingRow {
            visible: page.output.enabled === true
            divider: true
            title: qsTr("Résolution et fréquence")

            SettingCombo {
                Accessible.name: qsTr("Résolution et fréquence de rafraîchissement")
                model: page.output.modes ?? []
                selectedId: page.output.mode ?? ""
                enabled: page.editable && count > 1
                onChosen: id => ScreenSettings.setMode(page.output.id, id)
            }
        }

        SettingRow {
            visible: page.output.enabled === true
            divider: true
            title: qsTr("Mise à l’échelle")

            SettingCombo {
                Accessible.name: qsTr("Mise à l’échelle")
                model: page.scaleChoices
                selectedId: String(Math.round((page.output.scale ?? 1) * 1000) / 10)
                enabled: page.editable
                onChosen: id => ScreenSettings.setScale(page.output.id, Number(id) / 100)
            }
        }
    }

    SectionLabel {
        visible: page.enabledCount > 1
        text: qsTr("Plusieurs écrans")
    }

    SettingsGroup {
        visible: page.enabledCount > 1

        SettingRow {
            title: qsTr("Barre et dock sur tous les écrans")
            description: ThemeManager.allScreens
                ? qsTr("Chaque écran a sa barre et son dock ; les panneaux s'ouvrent sur l'écran utilisé")
                : qsTr("Barre et dock sur l'écran principal seulement ; le fond d'écran reste sur tous les écrans")

            OrbitSwitch {
                Accessible.name: qsTr("Barre et dock sur tous les écrans")
                checked: ThemeManager.allScreens
                onToggled: value => ThemeManager.allScreens = value
            }
        }
    }

    SectionLabel { text: qsTr("Luminosité") }

    SettingsGroup {
        SettingRow {
            title: DisplayControl.brightnessAvailable ? qsTr("Luminosité") : qsTr("Luminosité non réglable")
            description: DisplayControl.brightnessAvailable ? DisplayControl.brightness + " %"
                : qsTr("Utilisez les commandes de l’écran.")

            OrbitSlider {
                width: 190
                visible: DisplayControl.brightnessAvailable
                Accessible.name: qsTr("Luminosité")
                from: 1
                to: 100
                stepSize: 1
                value: DisplayControl.brightness
                onMoved: DisplayControl.setBrightness(Math.round(value))
            }
        }
    }

    SectionLabel { text: qsTr("Veilleuse") }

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
            title: qsTr("Veilleuse")
            description: !NightLightSettings.available ? qsTr("Indisponible : KWin ne la propose pas ici.")
                : !NightLightSettings.active ? qsTr("Des couleurs plus chaudes le soir, pour reposer les yeux.")
                : NightLightSettings.running ? qsTr("Active en ce moment · %1 K").arg(NightLightSettings.currentTemperature)
                : NightLightSettings.mode === "Times" ? qsTr("En attente jusqu’à %1").arg(NightLightSettings.eveningBegin)
                : qsTr("En attente du coucher du soleil")

            OrbitSwitch {
                Accessible.name: qsTr("Veilleuse")
                enabled: NightLightSettings.available
                checked: NightLightSettings.active
                onToggled: value => NightLightSettings.setActive(value)
            }
        }

        SettingRow {
            visible: NightLightSettings.active
            divider: true
            title: qsTr("Quand")

            SettingCombo {
                Accessible.name: qsTr("Quand activer la veilleuse")
                model: [
                    { id: "Automatic", label: qsTr("Du coucher au lever du soleil") },
                    { id: "Times", label: qsTr("Horaires personnalisés") },
                    { id: "Constant", label: qsTr("Toujours") }
                ]
                selectedId: NightLightSettings.mode
                onChosen: id => NightLightSettings.setMode(id)
            }
        }

        SettingRow {
            visible: NightLightSettings.active && NightLightSettings.mode === "Times"
            divider: true
            title: qsTr("De")
            description: qsTr("Début de la soirée")

            SettingCombo {
                Accessible.name: qsTr("Heure de début")
                model: nightLight.withTime(NightLightSettings.eveningBegin)
                selectedId: NightLightSettings.eveningBegin
                onChosen: id => NightLightSettings.setEveningBegin(id)
            }
        }

        SettingRow {
            visible: NightLightSettings.active && NightLightSettings.mode === "Times"
            divider: true
            title: qsTr("À")
            description: qsTr("Retour aux couleurs normales")

            SettingCombo {
                Accessible.name: qsTr("Heure de fin")
                model: nightLight.withTime(NightLightSettings.morningBegin)
                selectedId: NightLightSettings.morningBegin
                onChosen: id => NightLightSettings.setMorningBegin(id)
            }
        }

        SettingRow {
            visible: NightLightSettings.active
            divider: true
            title: qsTr("Température")
            description: qsTr("Plus la valeur est basse, plus la lumière est chaude.")

            SettingSlider {
                // Valeur sous le doigt : « value » ne change qu'au relâchement
                readonly property int shown: Math.round((from + visualPosition * (to - from)) / 100) * 100

                width: 230
                Accessible.name: qsTr("Température de la veilleuse")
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
