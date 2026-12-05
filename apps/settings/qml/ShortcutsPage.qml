pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Raccourcis : celui du lanceur (modifiable, appliqué aussitôt par
// le shell) et les touches multimédia gérées par Nashi.
ColumnLayout {
    id: page

    spacing: 10

    property string conflict: ""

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

    SettingRow {
        Layout.topMargin: 6

        title: "Autres raccourcis"
        description: "Fenêtres, bureaux virtuels, captures… restent réglables "
            + "dans les paramètres KDE en attendant leur page Nashi."
        iconName: "input-keyboard-symbolic"

        NButton {
            text: "Ouvrir"
            onClicked: Qt.openUrlExternally("systemsettings://kcm_keys")
        }
    }
}
