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
        title: "Raccourcis"
        subtitle: "Les raccourcis Nashi marchent partout, même quand une app a le clavier."
    }

    ErrorBanner {
        id: errorBanner
    }

    SettingRow {
        title: "Ouvrir le lanceur"
        description: {
            const keys = ShortcutHelper.systemLauncherKeys()
            return (keys !== "" ? "Toujours avec " + keys + ". " : "")
                + "Ajoutez un raccourci personnel si vous le souhaitez."
        }
        iconName: "preferences-desktop-keyboard-shortcut-symbolic"

        Row {
            spacing: 8

            ShortcutRecorder {
                sequence: ShortcutHelper.launcherShortcut

                onRecorded: (sequence) => {
                    const owner = ShortcutHelper.conflictFor(sequence)

                    if (owner !== "") {
                        errorBanner.show("« " + ShortcutHelper.displayText(sequence)
                            + " » est déjà utilisé par : " + owner + ".")
                        return
                    }

                    ShortcutHelper.launcherShortcut = sequence
                }
            }

            NButton {
                visible: ShortcutHelper.launcherShortcut !== ""
                text: "Retirer"
                onClicked: ShortcutHelper.resetLauncherShortcut()
            }
        }
    }

    SectionLabel {
        text: "Touches multimédia"
    }

    NCard {
        Layout.fillWidth: true

        spacing: 0

        Repeater {
            model: [
                { keys: "Volume +  /  Volume −", action: "Monter / baisser le son de 5 %" },
                { keys: "Maj + Volume +  /  −", action: "Par pas de 1 %" },
                { keys: "Muet", action: "Couper / rétablir le son" }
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
        text: "Fenêtres, bureaux, captures…"
    }

    SettingsGroup {
        SettingRow {
            title: "Catégorie"
            description: "Cliquez sur des touches pour les changer."

            SettingCombo {
                Accessible.name: "Catégorie de raccourcis"
                model: GlobalShortcuts.components
                selectedId: GlobalShortcuts.component
                onChosen: id => GlobalShortcuts.component = id
            }
        }

        SettingRow {
            divider: true
            title: "Rechercher"

            NTextField {
                id: filter

                width: 240
                inCard: true
                placeholderText: "Nom de l’action…"
                Accessible.name: "Rechercher un raccourci"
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
                        placeholder: "Aucun"
                        displayed: shortcut.modelData.keys
                        onRecorded: sequence => GlobalShortcuts.assign(shortcut.modelData.id, sequence)
                    }

                    NButton {
                        enabled: shortcut.modelData.keys !== ""
                        text: "Retirer"
                        onClicked: GlobalShortcuts.assign(shortcut.modelData.id, "")
                    }

                    NButton {
                        enabled: shortcut.modelData.custom
                        text: "Par défaut"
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
