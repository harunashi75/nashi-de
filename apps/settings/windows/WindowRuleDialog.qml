pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Créer ou modifier une règle de fenêtre : une application, puis ce que
// ses fenêtres doivent faire
NDialog {
    id: dialog

    // Règle modifiée ; id vide pour une nouvelle
    property var rule: ({})
    property string app: ""
    readonly property var behaviours: [
        { id: "above", title: qsTr("Toujours au premier plan") },
        { id: "maximize", title: qsTr("Ouvrir agrandie") },
        { id: "fullscreen", title: qsTr("Ouvrir en plein écran") },
        { id: "noborder", title: qsTr("Sans barre de titre") },
        { id: "skiptaskbar", title: qsTr("Ne pas montrer dans la liste des fenêtres") }
    ]
    property var chosen: ({})
    property string desktop: ""
    readonly property var matches: {
        const query = filter.text.trim().toLowerCase()
        return WindowRules.applications.filter(entry => query === ""
            || entry.name.toLowerCase().includes(query) || entry.id.toLowerCase().includes(query))
    }
    readonly property bool valid: app !== "" && (desktop !== "" || behaviours.some(entry => chosen[entry.id] === true))

    function edit(existing) {
        rule = existing ?? {}
        app = rule.app ?? ""
        const next = {}
        for (const entry of behaviours)
            next[entry.id] = rule[entry.id] === true
        chosen = next
        desktop = rule.desktop ?? ""
        filter.text = ""
        open()
    }

    function toggle(id, value) {
        const next = Object.assign({}, chosen)
        next[id] = value
        chosen = next
    }

    title: rule.id ? qsTr("Modifier la règle") : qsTr("Nouvelle règle")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(560, parent ? parent.width - 40 : 560)

    contentItem: ColumnLayout {
        spacing: 10

        Text {
            text: qsTr("Application")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            font.weight: Font.DemiBold
        }

        NTextField {
            id: filter

            Layout.fillWidth: true
            inCard: true
            placeholderText: dialog.app !== "" ? qsTr("Changer d’application…") : qsTr("Rechercher une application…")
            Accessible.name: qsTr("Rechercher une application")
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 170
            radius: Theme.radiusMedium
            color: Theme.surfaceColor

            ListView {
                id: apps

                anchors.fill: parent
                anchors.margins: 6
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: dialog.matches
                ScrollBar.vertical: NScrollBar {}

                delegate: ItemDelegate {
                    id: row

                    required property var modelData
                    readonly property bool selected: modelData.id === dialog.app

                    width: apps.width
                    padding: 8
                    Accessible.name: modelData.name
                    onClicked: dialog.app = modelData.id

                    contentItem: RowLayout {
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: row.modelData.name
                            elide: Text.ElideRight
                            color: row.selected ? Theme.inkColor : Theme.textColor
                            font.pixelSize: Theme.scaled(13)
                        }
                        Text {
                            textFormat: Text.PlainText
                            text: row.modelData.id
                            color: row.selected ? Theme.inkColor : Theme.mutedTextColor
                            font.pixelSize: Theme.scaled(12)
                        }
                    }

                    background: Rectangle {
                        radius: Theme.radiusMenuItem
                        color: row.selected ? Theme.accentColor
                            : row.hovered ? Theme.surfaceHoverColor : "transparent"
                    }
                }
            }
        }

        Text {
            text: qsTr("Ses fenêtres")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            font.weight: Font.DemiBold
            Layout.topMargin: 4
        }

        Repeater {
            model: dialog.behaviours

            delegate: RowLayout {
                id: option

                required property var modelData

                Layout.fillWidth: true

                Text {
                    Layout.fillWidth: true
                    text: option.modelData.title
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(13)
                }
                NSwitch {
                    Accessible.name: option.modelData.title
                    checked: dialog.chosen[option.modelData.id] === true
                    onToggled: value => dialog.toggle(option.modelData.id, value)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: WindowRules.desktops.length > 1

            Text {
                Layout.fillWidth: true
                text: qsTr("Ouvrir sur")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
            SettingCombo {
                Accessible.name: qsTr("Espace de travail")
                model: [{ id: "", label: qsTr("L’espace courant") }].concat(WindowRules.desktops)
                selectedId: dialog.desktop
                onChosen: id => dialog.desktop = id
            }
        }
    }

    footer: Item {
        implicitHeight: 58

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: parent.top
            spacing: 8

            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: qsTr("Enregistrer")
                enabled: dialog.valid
                onClicked: {
                    WindowRules.save(Object.assign({}, dialog.chosen, {
                        id: dialog.rule.id ?? "",
                        description: dialog.rule.description ?? "",
                        app: dialog.app,
                        desktop: dialog.desktop
                    }))
                    dialog.close()
                }
            }
        }
    }
}
