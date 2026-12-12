pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Raccourcis : celui du lanceur (appliqué aussitôt par le shell), les
// touches multimédia, puis ceux de KWin et des applications.
ColumnLayout {
    id: page

    spacing: 10

    property string conflict: ""

    // À chaque ouverture : la liste a pu changer, et une erreur s'affiche
    Component.onCompleted: GlobalShortcuts.reload()

    PageHeader {
        title: qsTr("Raccourcis")
        subtitle: qsTr("Les raccourcis Nashi marchent partout, même quand une app a le clavier.")
    }

    ErrorBanner {
        id: errorBanner
    }

    SectionLabel {
        text: qsTr("À connaître")
    }

    OrbitCard {
        Layout.fillWidth: true

        spacing: 0

        Repeater {
            // Relue après chaque changement : « actions » en est le signal
            model: {
                GlobalShortcuts.actions
                const keys = (component, action) => GlobalShortcuts.keysFor(component, action)
                const nashi = action => keys("nashi-desktop", action)
                const kwin = action => keys("kwin", action)
                // Montrer « Maj+1 », pas sa forme symbole (Méta+!)
                const spaces = all => {
                    const first = all.split(" ou ").find(key => /\+1$/.test(key))
                    return first ? first + " … 9" : ""
                }
                return [
                    { action: qsTr("Barre « Demande »"), keys: keys("plasmashell", "activate application launcher") },
                    { action: qsTr("Pulse"), keys: nashi("toggle-pulse") },
                    { action: qsTr("Verrouiller"), keys: keys("ksmserver", "Lock Session") },
                    { action: qsTr("Presse-papiers"), keys: nashi("clipboard-history") },
                    { action: qsTr("Terminal"), keys: nashi("open-terminal") },
                    { action: qsTr("Fichiers"), keys: nashi("open-files") },
                    { action: qsTr("Réglages"), keys: nashi("open-settings") },
                    { action: qsTr("Fermer la fenêtre"), keys: kwin("Window Close") },
                    { action: qsTr("Maximiser (Focus sous Spatial)"), keys: kwin("Window Maximize") },
                    { action: qsTr("Réduire"), keys: kwin("Window Minimize") },
                    { action: qsTr("Changer de fenêtre"), keys: kwin("Walk Through Windows") },
                    { action: qsTr("Aller à un espace"), keys: spaces(nashi("go-to-space-1")) },
                    { action: qsTr("Envoyer la fenêtre dans un espace"), keys: spaces(kwin("Window to Desktop 1")) },
                    { action: qsTr("Capturer une zone"), keys: nashi("screenshot-region") },
                    { action: qsTr("Activer Spatial"), keys: nashi("toggle-spatial") },
                    { action: qsTr("Spatial : Focus"), keys: nashi("spatial-focus") },
                    { action: qsTr("Spatial : plus de place"), keys: nashi("spatial-grow") },
                    { action: qsTr("Spatial : moins de place"), keys: nashi("spatial-shrink") },
                    { action: qsTr("Spatial : verrouiller la disposition"), keys: nashi("spatial-lock") }
                ].filter(row => row.keys !== "")
            }

            delegate: Item {
                id: known

                required property var modelData
                required property int index

                Layout.fillWidth: true
                implicitHeight: 36

                Rectangle {
                    visible: known.index > 0
                    width: parent.width
                    height: 1
                    color: Theme.hairlineColor
                }

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: known.modelData.action
                    color: Theme.textColor
                    font.pixelSize: 13
                }

                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: known.modelData.keys
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
            }
        }
    }

    SettingRow {
        title: qsTr("Ouvrir le lanceur")
        description: {
            const keys = ShortcutHelper.systemLauncherKeys()
            return keys !== "" ? qsTr("Toujours avec %1. Ajoutez un raccourci personnel si vous le souhaitez.").arg(keys)
                : qsTr("Ajoutez un raccourci personnel si vous le souhaitez.")
        }
        iconName: "preferences-desktop-keyboard-shortcut-symbolic"

        Row {
            spacing: 8

            ShortcutRecorder {
                sequence: ShortcutHelper.launcherShortcut

                onRecorded: (sequence) => {
                    const owner = ShortcutHelper.conflictFor(sequence)

                    if (owner !== "") {
                        errorBanner.show(qsTr("« %1 » est déjà utilisé par : %2.")
                            .arg(ShortcutHelper.displayText(sequence)).arg(owner))
                        return
                    }

                    ShortcutHelper.launcherShortcut = sequence
                }
            }

            NButton {
                visible: ShortcutHelper.launcherShortcut !== ""
                text: qsTr("Retirer")
                onClicked: ShortcutHelper.resetLauncherShortcut()
            }
        }
    }

    SectionLabel {
        text: qsTr("Touches multimédia")
    }

    OrbitCard {
        Layout.fillWidth: true

        spacing: 0

        Repeater {
            model: [
                { keys: qsTr("Volume +  /  Volume −"), action: qsTr("Monter / baisser le son de 5 %") },
                { keys: qsTr("Maj + Volume +  /  −"), action: qsTr("Par pas de 1 %") },
                { keys: qsTr("Muet"), action: qsTr("Couper / rétablir le son") }
            ]

            delegate: Item {
                id: keyRow

                required property var modelData
                required property int index

                Layout.fillWidth: true
                implicitHeight: 44

                Rectangle {
                    visible: keyRow.index > 0

                    width: parent.width
                    height: 1
                    color: Theme.hairlineColor
                }

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter

                    text: keyRow.modelData.action
                    color: Theme.textColor
                    font.pixelSize: 13
                }

                Rectangle {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    width: keyText.implicitWidth + 20
                    height: 28
                    radius: 9

                    color: Theme.panelCardColor
                    border.width: 1
                    border.color: Theme.hairlineColor

                    Text {
                        id: keyText

                        anchors.centerIn: parent

                        text: keyRow.modelData.keys
                        color: Theme.mutedTextColor
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
            }
        }
    }

    SectionLabel {
        text: qsTr("Fenêtres, bureaux, captures…")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("Catégorie")
            description: qsTr("Cliquez sur des touches pour les changer.")

            SettingCombo {
                Accessible.name: qsTr("Catégorie de raccourcis")
                model: GlobalShortcuts.components
                selectedId: GlobalShortcuts.component
                onChosen: id => GlobalShortcuts.component = id
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Rechercher")

            NTextField {
                id: filter

                width: 240
                inCard: true
                placeholderText: qsTr("Nom de l’action…")
                Accessible.name: qsTr("Rechercher un raccourci")
                selectByMouse: true
            }
        }

        Repeater {
            model: GlobalShortcuts.actions.filter(
                action => action.label.toLowerCase().includes(filter.text.toLowerCase()))

            SettingRow {
                id: shortcut

                required property var modelData

                divider: true
                title: modelData.label

                Row {
                    spacing: 8

                    ShortcutRecorder {
                        Accessible.name: shortcut.title
                        placeholder: qsTr("Aucun")
                        displayed: shortcut.modelData.keys
                        onRecorded: sequence => GlobalShortcuts.assign(shortcut.modelData.id, sequence)
                    }

                    NButton {
                        enabled: shortcut.modelData.keys !== ""
                        text: qsTr("Retirer")
                        onClicked: GlobalShortcuts.assign(shortcut.modelData.id, "")
                    }

                    NButton {
                        enabled: shortcut.modelData.custom
                        text: qsTr("Par défaut")
                        onClicked: GlobalShortcuts.restoreDefault(shortcut.modelData.id)
                    }
                }
            }
        }
    }

    Connections {
        target: GlobalShortcuts
        function onFailed(message) { errorBanner.show(message) }
    }
}
