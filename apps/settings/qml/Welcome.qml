pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Assistant au premier lancement (nashi-welcome), ouvert par
// le shell à la première connexion. Chaque choix s'applique tout de
// suite au bureau, comme dans Réglages. Fermer la fenêtre compte comme
// « vu » : l'assistant ne revient pas.
NWindow {
    id: window

    title: qsTr("Bienvenue dans Nashi")
    iconSource: "qrc:/nashi/icons/org.nashi.Welcome.svg"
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
                        text: qsTr("Nashi")
                        color: "#ffffff"
                        font.pixelSize: 44
                        font.weight: Font.Bold
                        font.letterSpacing: -2
                    }
                }

                StepHeader {
                    Layout.topMargin: 10
                    title: qsTr("Bienvenue dans Nashi")
                    subtitle: qsTr("Votre bureau est prêt. Quelques choix rapides pour le faire vôtre : chacun s'applique tout de suite et reste modifiable dans Réglages.")
                }
            }

            // 2. Apparence
            StepPage {
                StepHeader {
                    title: qsTr("Apparence")
                    subtitle: qsTr("Clair, sombre, ou selon l'heure ; puis la couleur des boutons et des sélections.")
                }

                SectionLabel { text: qsTr("Mode") }

                SettingsGroup {
                    padding: 15

                    ModeChooser {
                        Layout.fillWidth: true
                    }
                }

                SectionLabel { text: qsTr("Couleur d’accent") }

                SettingsGroup {
                    padding: 15

                    AccentChooser {}
                }
            }

            // 3. Fond d'écran
            StepPage {
                StepHeader {
                    title: qsTr("Fond d’écran")
                    subtitle: qsTr("Nashi Flow, un dégradé, une couleur ou l'une de vos images.")
                }

                WallpaperSection {
                    Layout.fillWidth: true
                }
            }

            // 4. Bureau et clavier
            StepPage {
                StepHeader {
                    title: qsTr("Bureau et clavier")
                    subtitle: qsTr("Votre disposition de clavier, et la barre « Demande » ou un dock.")
                }

                SettingsGroup {
                    SettingRow {
                        title: qsTr("Disposition du clavier")
                        description: InputSettings.layouts.length === 0 ? qsTr("Registre des dispositions XKB indisponible.") : ""

                        SettingCombo {
                            Accessible.name: qsTr("Disposition du clavier")
                            enabled: InputSettings.layouts.length > 0
                            model: InputSettings.layouts
                            selectedId: InputSettings.layout
                            placeholder: qsTr("Disposition système")
                            onChosen: id => InputSettings.setLayout(id)
                        }
                    }

                    SettingRow {
                        divider: true
                        title: qsTr("En haut de l’écran")
                        description: qsTr("Meta+Maj+T pour passer de l’un à l’autre.")

                        SettingCombo {
                            width: 220
                            Accessible.name: qsTr("En haut de l’écran")
                            model: [
                                { id: "vision", label: qsTr("Panneau Vision") },
                                { id: "classic", label: qsTr("Barre classique") }
                            ]
                            selectedId: ThemeManager.topStyle
                            onChosen: id => ThemeManager.topStyle = id
                        }
                    }

                    SettingRow {
                        divider: true
                        title: qsTr("En bas de l’écran")
                        description: qsTr("Meta+Maj+D pour passer de l’un à l’autre.")

                        SettingCombo {
                            width: 220
                            Accessible.name: qsTr("En bas de l’écran")
                            model: [
                                { id: "bar", label: qsTr("Barre « Demande »") },
                                { id: "dock", label: qsTr("Dock") }
                            ]
                            selectedId: ThemeManager.bottomStyle
                            onChosen: id => ThemeManager.bottomStyle = id
                        }
                    }

                    SettingRow {
                        visible: ThemeManager.bottomStyle === "dock"
                        divider: true
                        title: qsTr("Position du dock")

                        SettingCombo {
                            width: 220
                            Accessible.name: qsTr("Position du dock")
                            model: [
                                { id: "bottom", label: qsTr("En bas") },
                                { id: "left", label: qsTr("À gauche") },
                                { id: "right", label: qsTr("À droite") }
                            ]
                            selectedId: ThemeManager.dockPosition
                            onChosen: id => ThemeManager.dockPosition = id
                        }
                    }

                    SettingRow {
                        divider: true
                        title: qsTr("Nashi Spatial")
                        description: qsTr("Les fenêtres se disposent toutes seules. Meta+Maj+E pour changer.")

                        NSwitch {
                            Accessible.name: "Nashi Spatial"
                            checked: ThemeManager.spatial
                            onToggled: value => ThemeManager.spatial = value
                        }
                    }

                    SettingRow {
                        divider: true
                        title: qsTr("Accueil sur le bureau")
                        description: qsTr("L’heure, le salut et « En ce moment » sur le fond d’écran.")

                        NSwitch {
                            Accessible.name: qsTr("Accueil sur le bureau")
                            checked: ThemeManager.desktopClock
                            onToggled: value => ThemeManager.desktopClock = value
                        }
                    }
                }
            }

            // 5. C'est prêt
            StepPage {
                StepHeader {
                    title: qsTr("C’est prêt")
                    subtitle: qsTr("Quelques gestes utiles pour commencer.")
                }

                SettingsGroup {
                    Tip {
                        title: qsTr("Lanceur")
                        description: qsTr("Applications, fichiers, calculs et actions du système.")
                        keys: qsTr("Méta")
                    }

                    Tip {
                        divider: true
                        title: qsTr("Changer de fenêtre")
                        keys: qsTr("Alt + Tab")
                    }

                    Tip {
                        divider: true
                        title: qsTr("Historique du presse-papiers")
                        keys: qsTr("Méta + V")
                    }

                    Tip {
                        divider: true
                        title: qsTr("Pavé tactile")
                        description: qsTr("Trois doigts vers le haut : lanceur ; vers le bas : bureau. Quatre doigts vers le haut : vue d’ensemble.")
                        keys: qsTr("3 doigts")
                    }

                    Tip {
                        divider: true
                        title: qsTr("Menu du bureau")
                        description: qsTr("Fichiers, terminal, capture d’écran, personnalisation.")
                        keys: qsTr("Clic droit")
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
                text: qsTr("Passer")
                onClicked: window.close()
            }

            NButton {
                visible: window.step > 0
                text: qsTr("Retour")
                onClicked: window.step -= 1
            }

            NButton {
                visible: window.step === window.lastStep
                text: qsTr("Ouvrir les Réglages")
                onClicked: {
                    WelcomeSettings.openSettings()
                    window.close()
                }
            }

            NButton {
                primary: true
                text: window.step === 0 ? qsTr("Commencer")
                    : window.step === window.lastStep ? qsTr("Terminer") : qsTr("Suivant")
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
