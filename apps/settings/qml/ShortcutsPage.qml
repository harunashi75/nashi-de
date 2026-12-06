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

    NCard {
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
