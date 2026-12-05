pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Assistant au premier lancement (nashi-settings --welcome), ouvert par
// le shell à la première connexion. Chaque choix s'applique tout de
// suite au bureau, comme dans Réglages. Fermer la fenêtre compte comme
// « vu » : l'assistant ne revient pas.
NWindow {
    id: window

    title: "Bienvenue dans Nashi"
    iconSource: "qrc:/nashi/icons/org.nashi.Settings.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-settings.svg"
    width: 780
    height: 600
    minimumWidth: 560
    minimumHeight: 460
    visible: true

    property int step: 0
    readonly property int lastStep: steps.count - 1

    onClosing: WelcomeSettings.finish()

    // Titre d'étape
    component StepHeader: PageHeader {
        Layout.topMargin: 4
    }

    // Raccourci du dernier écran : touche à gauche, explication à droite
    component Tip: SettingRow {
        id: tip

        property string keys: ""

        Rectangle {
            implicitWidth: keyText.implicitWidth + 22
            implicitHeight: 30
            radius: 15
            color: Theme.surfaceHoverColor

            Text {
                id: keyText

                anchors.centerIn: parent
                text: tip.keys
                color: Theme.accentTextColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }
    }

    // Étape dans une zone qui défile si la fenêtre est petite
    component StepPage: Flickable {
        default property alias content: column.data

        clip: true
        contentWidth: width
        contentHeight: column.implicitHeight + 8
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: column

            width: parent.width - 12
            spacing: 10
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: 6
        spacing: 14

        StackLayout {
            id: steps

            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.step

            // 1. Bienvenue
            StepPage {
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 210
                    radius: 23
                    clip: true
                    color: "transparent"

                    NWallpaper {
                        anchors.fill: parent
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: 23
                        color: "transparent"
                        border.width: 1
                        border.color: Theme.hairlineColor
                    }

                    Text {
                        anchors.left: parent.left
                        anchors.bottom: parent.bottom
                        anchors.margins: 22
                        text: "Nashi"
                        color: "#ffffff"
                        font.pixelSize: 44
                        font.weight: Font.Bold
                        font.letterSpacing: -2
                    }
                }

                StepHeader {
                    Layout.topMargin: 10
                    title: "Bienvenue dans Nashi"
                    subtitle: "Votre bureau est prêt. Quelques choix rapides pour le faire vôtre : "
                        + "chacun s'applique tout de suite et reste modifiable dans Réglages."
                }
            }

            // 2. Apparence
            StepPage {
                StepHeader {
                    title: "Apparence"
                    subtitle: "Clair, sombre, ou selon l'heure ; puis la couleur des boutons et des sélections."
                }

                SectionLabel { text: "Mode" }

                SettingsGroup {
                    padding: 15

                    ModeChooser {
                        Layout.fillWidth: true
                    }
                }

                SectionLabel { text: "Couleur d’accent" }

                SettingsGroup {
                    padding: 15

                    AccentChooser {}
                }
            }

            // 3. Fond d'écran
            StepPage {
                StepHeader {
                    title: "Fond d’écran"
                    subtitle: "Nashi Flow, un dégradé, une couleur ou l'une de vos images."
                }

                WallpaperSection {
                    Layout.fillWidth: true
                }
            }

            // 4. Bureau et clavier
            StepPage {
                StepHeader {
                    title: "Bureau et clavier"
                    subtitle: "Votre disposition de clavier et la place du dock."
                }

                SettingsGroup {
                    SettingRow {
                        title: "Disposition du clavier"
                        description: InputSettings.layouts.length === 0 ? "Registre des dispositions XKB indisponible." : ""

                        SettingCombo {
                            Accessible.name: "Disposition du clavier"
                            enabled: InputSettings.layouts.length > 0
                            model: InputSettings.layouts
                            selectedId: InputSettings.layout
                            placeholder: "Disposition système"
                            onChosen: id => InputSettings.setLayout(id)
                        }
                    }

                    SettingRow {
                        divider: true
                        title: "Position du dock"

                        SettingCombo {
                            width: 220
                            Accessible.name: "Position du dock"
                            model: [
                                { id: "bottom", label: "En bas" },
                                { id: "left", label: "À gauche" },
                                { id: "right", label: "À droite" }
                            ]
                            selectedId: ThemeManager.dockPosition
                            onChosen: id => ThemeManager.dockPosition = id
                        }
                    }

                    SettingRow {
                        divider: true
                        title: "Horloge sur le bureau"
                        description: "La grande horloge à droite du fond d’écran."

                        NSwitch {
                            Accessible.name: "Horloge sur le bureau"
                            checked: ThemeManager.desktopClock
                            onToggled: value => ThemeManager.desktopClock = value
                        }
                    }
                }
            }

            // 5. C'est prêt
            StepPage {
                StepHeader {
                    title: "C’est prêt"
                    subtitle: "Quelques gestes utiles pour commencer."
                }

                SettingsGroup {
                    Tip {
                        title: "Lanceur"
                        description: "Applications, fichiers, calculs et actions du système."
                        keys: "Méta"
                    }

                    Tip {
                        divider: true
                        title: "Changer de fenêtre"
                        keys: "Alt + Tab"
                    }

                    Tip {
                        divider: true
                        title: "Historique du presse-papiers"
                        keys: "Méta + V"
                    }

                    Tip {
                        divider: true
                        title: "Pavé tactile"
                        description: "Trois doigts vers le haut : lanceur ; vers le bas : bureau. "
                            + "Quatre doigts vers le haut : vue d’ensemble."
                        keys: "3 doigts"
                    }

                    Tip {
                        divider: true
                        title: "Menu du bureau"
                        description: "Fichiers, terminal, capture d’écran, personnalisation."
                        keys: "Clic droit"
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Avancement
            Row {
                spacing: 6
                Layout.alignment: Qt.AlignVCenter

                Repeater {
                    model: steps.count

                    Rectangle {
                        required property int index

                        width: index === window.step ? 22 : 8
                        height: 8
                        radius: 4
                        color: index === window.step ? Theme.accentColor : Theme.hairlineColor

                        Behavior on width {
                            NumberAnimation { duration: Theme.motionFast }
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            NButton {
                visible: window.step === 0
                text: "Passer"
                onClicked: window.close()
            }

            NButton {
                visible: window.step > 0
                text: "Retour"
                onClicked: window.step -= 1
            }

            NButton {
                visible: window.step === window.lastStep
                text: "Ouvrir les Réglages"
                onClicked: {
                    WelcomeSettings.openSettings()
                    window.close()
                }
            }

            NButton {
                primary: true
                text: window.step === 0 ? "Commencer"
                    : window.step === window.lastStep ? "Terminer" : "Suivant"
                onClicked: {
                    if (window.step === window.lastStep)
                        window.close()
                    else
                        window.step += 1
                }
            }
        }
    }
}
