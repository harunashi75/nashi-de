pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Choisir une application installée à ouvrir à la connexion
NDialog {
    id: dialog

    property string chosen: ""
    readonly property var matches: {
        const query = filter.text.trim().toLowerCase()
        return AutostartSettings.applications.filter(entry => query === ""
            || entry.name.toLowerCase().includes(query) || entry.id.toLowerCase().includes(query))
    }

    function start() {
        chosen = ""
        filter.text = ""
        open()
        filter.forceActiveFocus()
    }

    function add() {
        if (chosen === "")
            return
        if (AutostartSettings.addApplication(chosen))
            close()
    }

    title: qsTr("Ajouter une application")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, parent ? parent.width - 40 : 480)

    contentItem: ColumnLayout {
        spacing: 10

        NTextField {
            id: filter

            Layout.fillWidth: true
            inCard: true
            placeholderText: qsTr("Rechercher une application…")
            Accessible.name: qsTr("Rechercher une application")
            onAccepted: {
                if (dialog.matches.length === 1) {
                    dialog.chosen = dialog.matches[0].id
                    dialog.add()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 280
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
                    readonly property bool selected: modelData.id === dialog.chosen

                    width: apps.width
                    padding: 8
                    Accessible.name: modelData.name
                    onClicked: dialog.chosen = modelData.id
                    onDoubleClicked: {
                        dialog.chosen = modelData.id
                        dialog.add()
                    }

                    contentItem: RowLayout {
                        spacing: 10

                        NIcon {
                            name: row.modelData.icon
                            // Icône en couleurs, sans teinte
                            tint: "transparent"
                            size: 22
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: row.modelData.name
                            elide: Text.ElideRight
                            color: row.selected ? Theme.inkColor : Theme.textColor
                            font.pixelSize: Theme.scaled(13)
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
                text: qsTr("Ajouter")
                enabled: dialog.chosen !== ""
                onClicked: dialog.add()
            }
        }
    }
}
