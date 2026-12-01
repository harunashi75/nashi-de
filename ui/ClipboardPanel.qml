pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiUI

Rectangle {
    id: panel

    signal closeRequested()
    property int maximumListHeight: 360

    implicitWidth: 380
    implicitHeight: content.implicitHeight + 32
    radius: 28
    color: Theme.panelColor
    border.color: Theme.borderColor
    border.width: 1

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        id: content

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                text: "Presse-papiers"
                color: Theme.textColor
                font.pixelSize: 19
                font.bold: true
            }

            ShellButton {
                text: "Effacer"
                enabled: ClipboardHistory.entries.length > 0
                Accessible.name: "Effacer l’historique"
                onClicked: ClipboardHistory.clear()
            }
        }

        Text {
            Layout.fillWidth: true
            visible: ClipboardHistory.entries.length === 0
            text: ClipboardHistory.paused ? "Historique en pause" : "Aucun texte copié"
            color: Theme.mutedTextColor
            font.pixelSize: 13
        }

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, panel.maximumListHeight)
            visible: count > 0
            clip: true
            spacing: 5
            model: ClipboardHistory.entries
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { width: 6 }

            delegate: RowLayout {
                id: item

                required property var modelData
                width: list.width - 9
                height: 38
                spacing: 5

                ShellButton {
                    id: restoreButton

                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    implicitHeight: 38
                    text: item.modelData.preview
                    Accessible.description: "Recopier dans le presse-papiers"

                    contentItem: Text {
                        text: restoreButton.text
                        textFormat: Text.PlainText
                        leftPadding: 10
                        rightPadding: 10
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        color: Theme.textColor
                        font.pixelSize: 13
                    }

                    onClicked: {
                        ClipboardHistory.restore(item.modelData.id)
                        panel.closeRequested()
                    }
                }

                ShellButton {
                    text: "×"
                    quiet: true
                    implicitWidth: 34
                    Accessible.name: "Retirer cette entrée"
                    onClicked: ClipboardHistory.remove(item.modelData.id)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                text: "Historique de cette session"
                color: Theme.mutedTextColor
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }

            ShellButton {
                text: ClipboardHistory.paused ? "Reprendre" : "Mettre en pause"
                quiet: true
                onClicked: ClipboardHistory.paused = !ClipboardHistory.paused
            }
        }
    }
}
