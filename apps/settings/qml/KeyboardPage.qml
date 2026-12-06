import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    signal shortcutsRequested()
    property string selectedPointer: ""
    readonly property var pointer: InputSettings.pointers.find(device => device.id === selectedPointer)
        ?? InputSettings.pointers[0] ?? ({})

    spacing: 10

    Connections {
        target: InputSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    PageHeader {
        title: "Clavier et souris"
        subtitle: "Disposition, vitesse, pavé tactile, gestes"
    }

    ErrorBanner { id: errorBanner }

    SectionLabel { text: "Clavier" }

    SettingsGroup {
        SettingRow {
            title: "Disposition principale"
            description: InputSettings.layouts.length === 0 ? "Registre des dispositions XKB indisponible." : ""

            SettingCombo {
                Accessible.name: "Disposition principale"
                enabled: InputSettings.layouts.length > 0
                model: InputSettings.layouts
                selectedId: InputSettings.layout
                placeholder: "Disposition système"
                onChosen: id => InputSettings.setLayout(id)
            }
        }

        SettingRow {
            visible: InputSettings.variants.length > 1 && InputSettings.layout !== ""
            divider: true
            title: "Variante"

            SettingCombo {
                Accessible.name: "Variante du clavier"
                model: InputSettings.variants
                selectedId: InputSettings.variant
                onChosen: id => InputSettings.setVariant(id)
            }
        }

        SettingRow {
            divider: true
            title: "Essai de saisie"

            NTextField {
                width: 240
                inCard: true
                placeholderText: "Tapez quelques caractères…"
                Accessible.name: "Essai de la disposition du clavier"
                selectByMouse: true
            }
        }

        SettingRow {
            divider: true
            title: "Méthode de saisie"
            description: InputMethodSettings.methods.length > 1
                ? "Pour le japonais, le chinois… ou un clavier à l’écran. Les anciennes applications X11 suivent à la prochaine connexion."
                : "Aucune installée (fcitx5, par exemple)."

            SettingCombo {
                Accessible.name: "Méthode de saisie"
                enabled: InputMethodSettings.methods.length > 1
                model: InputMethodSettings.methods
                selectedId: InputMethodSettings.current
                placeholder: "Aucune"
                onChosen: id => InputMethodSettings.setCurrent(id)
            }
        }

        SettingRow {
            divider: true
            title: "Raccourcis"
            description: "Lanceur, fenêtres et volume."

            NButton {
                text: "Ouvrir"
                onClicked: page.shortcutsRequested()
            }
        }
    }

    SectionLabel { text: "Souris et pavé tactile" }

    SettingsGroup {
        SettingRow {
            title: {
                if (InputSettings.pointers.length > 0)
                    return "Périphérique"
                if (!InputSettings.pointersReady)
                    return "Recherche des périphériques…"
                if (!InputSettings.pointersAvailable)
                    return "Service de réglage du pointeur indisponible"
                return "Aucun pointeur configurable"
            }
            description: page.pointer.id
                ? page.pointer.touchpad ? "Pavé tactile" : "Souris ou autre pointeur"
                : ""

            SettingCombo {
                visible: InputSettings.pointers.length > 0
                enabled: !InputSettings.busy
                Accessible.name: "Périphérique de pointage"
                model: InputSettings.pointers
                selectedId: page.pointer.id ?? ""
                onChosen: id => page.selectedPointer = id
            }
        }

        SettingRow {
            visible: page.pointer.pointerAcceleration !== undefined
            divider: true
            title: "Vitesse du pointeur"

            SettingSlider {
                id: speed
                width: 230
                valueText: Math.round((pressed ? valueAt(position) : savedValue) * 100) + " %"
                enabled: !InputSettings.busy
                Accessible.name: "Vitesse du pointeur"
                from: -1
                to: 1
                stepSize: 0.05
                savedValue: page.pointer.pointerAcceleration ?? 0
                onCommitted: value => InputSettings.setPointerProperty(page.pointer.id, "pointerAcceleration", value)
            }
        }

        Repeater {
            model: [
                { key: "leftHanded", title: "Mode gaucher" },
                { key: "naturalScroll", title: "Défilement naturel" },
                { key: "tapToClick", title: "Toucher pour cliquer" },
                { key: "disableWhileTyping", title: "Ignorer le pavé tactile pendant la frappe" }
            ]

            SettingRow {
                id: option

                required property var modelData
                visible: page.pointer[modelData.key] !== undefined
                divider: true
                title: modelData.title

                NSwitch {
                    enabled: !InputSettings.busy
                    Accessible.name: option.title
                    checked: page.pointer[option.modelData.key] ?? false
                    onToggled: value => InputSettings.setPointerProperty(page.pointer.id, option.modelData.key, value)
                }
            }
        }
    }

    SectionLabel { text: "Gestes du pavé tactile" }

    SettingsGroup {
        SettingRow {
            title: "Gestes Nashi"
            description: "Quatre doigts vers le haut ouvrent toujours la vue d'ensemble, vers la gauche ou la droite ils changent de bureau"

            NSwitch {
                Accessible.name: "Gestes Nashi"
                checked: GestureSettings.enabled
                onToggled: value => GestureSettings.enabled = value
            }
        }

        Repeater {
            model: GestureSettings.gestures

            SettingRow {
                id: gesture

                required property var modelData
                divider: true
                enabled: GestureSettings.enabled
                title: modelData.label

                SettingCombo {
                    Accessible.name: gesture.title
                    model: GestureSettings.choices
                    selectedId: GestureSettings.actions[gesture.modelData.id] ?? "none"
                    onChosen: id => GestureSettings.setAction(gesture.modelData.id, id)
                }
            }
        }
    }
}
