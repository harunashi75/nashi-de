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
                text: qsTr("Presse-papiers")
                color: Theme.textColor
                font.pixelSize: 19
                font.bold: true
            }

            ShellButton {
                text: qsTr("Effacer")
                enabled: ClipboardHistory.entries.length > 0
                Accessible.name: qsTr("Effacer l’historique")
                onClicked: ClipboardHistory.clear()
            }
        }

        Text {
            Layout.fillWidth: true
            visible: ClipboardHistory.entries.length === 0
            text: ClipboardHistory.paused ? qsTr("Historique en pause") : qsTr("Aucun texte copié")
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
            ScrollBar.vertical: NScrollBar {}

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
                    Accessible.description: qsTr("Recopier dans le presse-papiers")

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
                    text: qsTr("×")
                    quiet: true
                    implicitWidth: 34
                    Accessible.name: qsTr("Retirer cette entrée")
                    onClicked: ClipboardHistory.remove(item.modelData.id)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                text: qsTr("Historique de cette session")
                color: Theme.mutedTextColor
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }

            ShellButton {
                text: ClipboardHistory.paused ? qsTr("Reprendre") : qsTr("Mettre en pause")
                quiet: true
                onClicked: ClipboardHistory.paused = !ClipboardHistory.paused
            }
        }
    }
}
