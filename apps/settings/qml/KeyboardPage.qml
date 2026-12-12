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
        title: qsTr("Clavier et souris")
        subtitle: qsTr("Disposition, vitesse, pavé tactile, gestes")
    }

    ErrorBanner { id: errorBanner }

    SectionLabel { text: qsTr("Clavier") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Disposition principale")
            description: InputSettings.layouts.length === 0 ? qsTr("Registre des dispositions XKB indisponible.") : ""

            SettingCombo {
                Accessible.name: qsTr("Disposition principale")
                enabled: InputSettings.layouts.length > 0
                model: InputSettings.layouts
                selectedId: InputSettings.layout
                placeholder: qsTr("Disposition système")
                onChosen: id => InputSettings.setLayout(id)
            }
        }

        SettingRow {
            visible: InputSettings.variants.length > 1 && InputSettings.layout !== ""
            divider: true
            title: qsTr("Variante")

            SettingCombo {
                Accessible.name: qsTr("Variante du clavier")
                model: InputSettings.variants
                selectedId: InputSettings.variant
                onChosen: id => InputSettings.setVariant(id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Essai de saisie")

            NTextField {
                width: 240
                inCard: true
                placeholderText: qsTr("Tapez quelques caractères…")
                Accessible.name: qsTr("Essai de la disposition du clavier")
                selectByMouse: true
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Méthode de saisie")
            description: InputMethodSettings.methods.length > 1
                ? qsTr("Pour le japonais, le chinois… ou un clavier à l’écran. Les anciennes applications X11 suivent à la prochaine connexion.")
                : qsTr("Aucune installée (fcitx5, par exemple).")

            SettingCombo {
                Accessible.name: qsTr("Méthode de saisie")
                enabled: InputMethodSettings.methods.length > 1
                model: InputMethodSettings.methods
                selectedId: InputMethodSettings.current
                placeholder: qsTr("Aucune")
                onChosen: id => InputMethodSettings.setCurrent(id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Raccourcis")
            description: qsTr("Lanceur, fenêtres et volume.")

            NButton {
                text: qsTr("Ouvrir")
                onClicked: page.shortcutsRequested()
            }
        }
    }

    SectionLabel { text: qsTr("Souris et pavé tactile") }

    SettingsGroup {
        SettingRow {
            title: {
                if (InputSettings.pointers.length > 0)
                    return qsTr("Périphérique")
                if (!InputSettings.pointersReady)
                    return qsTr("Recherche des périphériques…")
                if (!InputSettings.pointersAvailable)
                    return qsTr("Service de réglage du pointeur indisponible")
                return qsTr("Aucun pointeur configurable")
            }
            description: page.pointer.id
                ? page.pointer.touchpad ? qsTr("Pavé tactile") : qsTr("Souris ou autre pointeur")
                : ""

            SettingCombo {
                visible: InputSettings.pointers.length > 0
                enabled: !InputSettings.busy
                Accessible.name: qsTr("Périphérique de pointage")
                model: InputSettings.pointers
                selectedId: page.pointer.id ?? ""
                onChosen: id => page.selectedPointer = id
            }
        }

        SettingRow {
            visible: page.pointer.pointerAcceleration !== undefined
            divider: true
            title: qsTr("Vitesse du pointeur")

            SettingSlider {
                id: speed
                width: 230
                valueText: Math.round((pressed ? valueAt(position) : savedValue) * 100) + " %"
                enabled: !InputSettings.busy
                Accessible.name: qsTr("Vitesse du pointeur")
                from: -1
                to: 1
                stepSize: 0.05
                savedValue: page.pointer.pointerAcceleration ?? 0
                onCommitted: value => InputSettings.setPointerProperty(page.pointer.id, "pointerAcceleration", value)
            }
        }

        Repeater {
            model: [
                { key: "leftHanded", title: qsTr("Mode gaucher") },
                { key: "naturalScroll", title: qsTr("Défilement naturel") },
                { key: "tapToClick", title: qsTr("Toucher pour cliquer") },
                { key: "disableWhileTyping", title: qsTr("Ignorer le pavé tactile pendant la frappe") }
            ]

            SettingRow {
                id: option

                required property var modelData
                visible: page.pointer[modelData.key] !== undefined
                divider: true
                title: modelData.title

                OrbitSwitch {
                    enabled: !InputSettings.busy
                    Accessible.name: option.title
                    checked: page.pointer[option.modelData.key] ?? false
                    onToggled: value => InputSettings.setPointerProperty(page.pointer.id, option.modelData.key, value)
                }
            }
        }
    }

    SectionLabel { text: qsTr("Gestes du pavé tactile") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Gestes Nashi")
            description: qsTr("Quatre doigts vers le haut ouvrent toujours la vue d'ensemble, vers la gauche ou la droite ils changent de bureau")

            OrbitSwitch {
                Accessible.name: qsTr("Gestes Nashi")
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
