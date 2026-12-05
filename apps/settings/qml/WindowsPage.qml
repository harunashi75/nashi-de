import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Fenêtres : Alt+Tab, mosaïque et effets de KWin
ColumnLayout {
    id: page

    readonly property var options: WindowSettings.options

    spacing: 10

    PageHeader {
        title: "Fenêtres"
        subtitle: "Changement de fenêtre, mosaïque, effets et règles"
    }

    SectionLabel { text: "Changer de fenêtre (Alt+Tab)" }

    SettingsGroup {
        SettingRow {
            title: "Présentation"
            description: page.options.switcher === "nashi" ? "Vignettes des fenêtres, aux couleurs de Nashi."
                : "Sélecteur de KDE : il dépend de Plasma."

            SettingCombo {
                Accessible.name: "Présentation du sélecteur de fenêtres"
                model: WindowSettings.switchers
                selectedId: page.options.switcher ?? ""
                placeholder: page.options.switcher ?? ""
                onChosen: id => WindowSettings.setOption("switcher", id)
            }
        }

        SettingRow {
            divider: true
            title: "Fenêtres de tous les espaces de travail"
            description: "Sinon, seulement celles de l’espace courant."

            NSwitch {
                Accessible.name: "Fenêtres de tous les espaces de travail"
                checked: page.options.allDesktops === true
                onToggled: value => WindowSettings.setOption("allDesktops", value)
            }
        }

        SettingRow {
            divider: true
            title: "Une seule fenêtre par application"

            NSwitch {
                Accessible.name: "Une seule fenêtre par application"
                checked: page.options.onePerApp === true
                onToggled: value => WindowSettings.setOption("onePerApp", value)
            }
        }
    }

    SectionLabel { text: "Mosaïque" }

    SettingsGroup {
        SettingRow {
            title: "Agrandir en glissant vers le haut"
            description: "Déposer une fenêtre contre le haut de l’écran l’agrandit."

            NSwitch {
                Accessible.name: "Agrandir en glissant vers le haut"
                checked: page.options.edgeMaximize === true
                onToggled: value => WindowSettings.setOption("edgeMaximize", value)
            }
        }

        SettingRow {
            divider: true
            title: "Ancrer sur les côtés et dans les coins"
            description: "Déposer une fenêtre contre un bord lui donne la moitié ou le quart de l’écran."

            NSwitch {
                Accessible.name: "Ancrer sur les côtés et dans les coins"
                checked: page.options.edgeTiling === true
                onToggled: value => WindowSettings.setOption("edgeTiling", value)
            }
        }

        SettingRow {
            divider: true
            title: "Au clavier"
            description: "Meta+← ou → : moitié de l’écran · Meta+↑ : agrandir\n"
                + "Meta+T : dessiner sa propre mosaïque · Maj en glissant : placer dans une case"
        }
    }

    SectionLabel { text: "Effets" }

    SettingsGroup {
        SettingRow {
            title: "Coin actif"
            description: "La souris dans le coin en haut à gauche ouvre la vue d’ensemble."

            NSwitch {
                Accessible.name: "Coin actif"
                checked: page.options.hotCorner === true
                onToggled: value => WindowSettings.setOption("hotCorner", value)
            }
        }

        SettingRow {
            divider: true
            title: "Flou derrière les surfaces transparentes"

            NSwitch {
                Accessible.name: "Flou"
                checked: page.options.blur === true
                onToggled: value => WindowSettings.setOption("blur", value)
            }
        }

        SettingRow {
            divider: true
            title: "Secouer la souris pour la retrouver"
            description: "Le pointeur grossit un instant."

            NSwitch {
                Accessible.name: "Secouer la souris pour la retrouver"
                checked: page.options.shakecursor === true
                onToggled: value => WindowSettings.setOption("shakecursor", value)
            }
        }

        SettingRow {
            divider: true
            title: "Réduire en lampe magique"
            description: "La fenêtre s’écoule vers le dock au lieu de rétrécir."

            NSwitch {
                Accessible.name: "Réduire en lampe magique"
                checked: page.options.magiclamp === true
                onToggled: value => WindowSettings.setOption("magiclamp", value)
            }
        }

        SettingRow {
            divider: true
            title: "Fenêtres élastiques"
            description: "Les fenêtres ondulent quand on les déplace."

            NSwitch {
                Accessible.name: "Fenêtres élastiques"
                checked: page.options.wobbly === true
                onToggled: value => WindowSettings.setOption("wobbly", value)
            }
        }
    }

    SectionLabel { text: "Règles des applications" }

    WindowRuleDialog { id: ruleDialog }

    SettingsGroup {
        SettingRow {
            title: "Règles"
            description: WindowRules.rules.length === 0
                ? "Par exemple : garder une app au premier plan, ou l’ouvrir sur un espace donné."
                : WindowRules.rules.length + (WindowRules.rules.length === 1 ? " règle" : " règles")

            NButton {
                text: "＋ Ajouter"
                onClicked: ruleDialog.edit({})
            }
        }

        Repeater {
            model: WindowRules.rules

            delegate: SettingRow {
                id: ruleRow

                required property var modelData
                readonly property var labels: ({
                    above: "premier plan", maximize: "agrandie", fullscreen: "plein écran",
                    noborder: "sans barre de titre", skiptaskbar: "hors du dock"
                })

                divider: true
                title: modelData.appName
                description: {
                    const parts = Object.keys(labels).filter(key => modelData[key] === true).map(key => labels[key])
                    if (modelData.desktop !== "") {
                        const target = WindowRules.desktops.find(entry => entry.id === modelData.desktop)
                        parts.push("sur " + (target ? target.label : "un autre espace"))
                    }
                    return parts.length > 0 ? parts.join(" · ") : "Règle avancée (faite dans Plasma)"
                }

                Row {
                    spacing: 8

                    NButton {
                        text: "Modifier"
                        onClicked: ruleDialog.edit(ruleRow.modelData)
                    }
                    NButton {
                        text: "Supprimer"
                        onClicked: WindowRules.remove(ruleRow.modelData.id)
                    }
                }
            }
        }
    }
}
