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
        title: qsTr("Fenêtres")
        subtitle: qsTr("Changement de fenêtre, mosaïque, effets et règles")
    }

    SectionLabel { text: "Nashi Spatial" }

    SettingsGroup {
        SettingRow {
            title: qsTr("Disposer les fenêtres automatiquement")
            description: qsTr("Meta+Maj+E pour l’activer ou le désactiver, Meta+Maj+F pour le Focus.")

            OrbitSwitch {
                Accessible.name: "Nashi Spatial"
                checked: ThemeManager.spatial
                onToggled: value => ThemeManager.spatial = value
            }
        }
    }

    SectionLabel { text: qsTr("Changer de fenêtre (Alt+Tab)") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Présentation")
            description: page.options.switcher === "nashi" ? qsTr("Vignettes des fenêtres, aux couleurs de Nashi.")
                : qsTr("Sélecteur de KDE : il dépend de Plasma.")

            SettingCombo {
                Accessible.name: qsTr("Présentation du sélecteur de fenêtres")
                model: WindowSettings.switchers
                selectedId: page.options.switcher ?? ""
                placeholder: page.options.switcher ?? ""
                onChosen: id => WindowSettings.setOption("switcher", id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Fenêtres de tous les espaces de travail")
            description: qsTr("Sinon, seulement celles de l’espace courant.")

            OrbitSwitch {
                Accessible.name: qsTr("Fenêtres de tous les espaces de travail")
                checked: page.options.allDesktops === true
                onToggled: value => WindowSettings.setOption("allDesktops", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Une seule fenêtre par application")

            OrbitSwitch {
                Accessible.name: qsTr("Une seule fenêtre par application")
                checked: page.options.onePerApp === true
                onToggled: value => WindowSettings.setOption("onePerApp", value)
            }
        }
    }

    SectionLabel { text: qsTr("Mosaïque") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Agrandir en glissant vers le haut")
            description: qsTr("Déposer une fenêtre contre le haut de l’écran l’agrandit.")

            OrbitSwitch {
                Accessible.name: qsTr("Agrandir en glissant vers le haut")
                checked: page.options.edgeMaximize === true
                onToggled: value => WindowSettings.setOption("edgeMaximize", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Ancrer sur les côtés et dans les coins")
            description: qsTr("Déposer une fenêtre contre un bord lui donne la moitié ou le quart de l’écran.")

            OrbitSwitch {
                Accessible.name: qsTr("Ancrer sur les côtés et dans les coins")
                checked: page.options.edgeTiling === true
                onToggled: value => WindowSettings.setOption("edgeTiling", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Au clavier")
            description: qsTr("Meta+← ou → : moitié de l’écran · Meta+↑ : agrandir\nMeta+T : dessiner sa propre mosaïque · Maj en glissant : placer dans une case")
        }
    }

    SectionLabel { text: qsTr("Effets") }

    SettingsGroup {
        SettingRow {
            title: qsTr("Coin actif")
            description: qsTr("La souris dans le coin en haut à gauche ouvre la vue d’ensemble.")

            OrbitSwitch {
                Accessible.name: qsTr("Coin actif")
                checked: page.options.hotCorner === true
                onToggled: value => WindowSettings.setOption("hotCorner", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Flou derrière les surfaces transparentes")

            OrbitSwitch {
                Accessible.name: qsTr("Flou")
                checked: page.options.blur === true
                onToggled: value => WindowSettings.setOption("blur", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Secouer la souris pour la retrouver")
            description: qsTr("Le pointeur grossit un instant.")

            OrbitSwitch {
                Accessible.name: qsTr("Secouer la souris pour la retrouver")
                checked: page.options.shakecursor === true
                onToggled: value => WindowSettings.setOption("shakecursor", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Réduire en lampe magique")
            description: qsTr("La fenêtre s’écoule vers le dock au lieu de rétrécir.")

            OrbitSwitch {
                Accessible.name: qsTr("Réduire en lampe magique")
                checked: page.options.magiclamp === true
                onToggled: value => WindowSettings.setOption("magiclamp", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Fenêtres élastiques")
            description: qsTr("Les fenêtres ondulent quand on les déplace.")

            OrbitSwitch {
                Accessible.name: qsTr("Fenêtres élastiques")
                checked: page.options.wobbly === true
                onToggled: value => WindowSettings.setOption("wobbly", value)
            }
        }
    }

    SectionLabel { text: qsTr("Règles des applications") }

    WindowRuleDialog { id: ruleDialog }

    SettingsGroup {
        SettingRow {
            title: qsTr("Règles")
            description: WindowRules.rules.length === 0
                ? qsTr("Par exemple : garder une app au premier plan, ou l’ouvrir sur un espace donné.")
                : qsTr("%n règle(s)", "", WindowRules.rules.length)

            NButton {
                text: qsTr("+ Ajouter")
                onClicked: ruleDialog.edit({})
            }
        }

        Repeater {
            model: WindowRules.rules

            delegate: SettingRow {
                id: ruleRow

                required property var modelData
                readonly property var labels: ({
                    above: qsTr("premier plan"), maximize: qsTr("agrandie"), fullscreen: qsTr("plein écran"),
                    noborder: qsTr("sans barre de titre"), skiptaskbar: qsTr("hors du dock")
                })

                divider: true
                title: modelData.appName
                description: {
                    const parts = Object.keys(labels).filter(key => modelData[key] === true).map(key => labels[key])
                    if (modelData.desktop !== "") {
                        const target = WindowRules.desktops.find(entry => entry.id === modelData.desktop)
                        parts.push(target ? qsTr("sur %1").arg(target.label) : qsTr("sur un autre espace"))
                    }
                    return parts.length > 0 ? parts.join(" · ") : qsTr("Règle avancée (faite dans Plasma)")
                }

                Row {
                    spacing: 8

                    NButton {
                        text: qsTr("Modifier")
                        onClicked: ruleDialog.edit(ruleRow.modelData)
                    }
                    NButton {
                        text: qsTr("Supprimer")
                        onClicked: WindowRules.remove(ruleRow.modelData.id)
                    }
                }
            }
        }
    }
}
