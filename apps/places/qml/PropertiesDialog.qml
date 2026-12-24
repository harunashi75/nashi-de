pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiPlaces

NDialog {
    id: dialog

    property string errorText: ""
    readonly property var accessLevels: [qsTr("Aucun accès"), qsTr("Lecture seule"), qsTr("Lecture et écriture")]

    function show(urls) {
        errorText = ""
        properties.load(urls)
        scroll.contentY = 0
        open()
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 430)
    modal: true
    title: qsTr("Propriétés")
    standardButtons: Dialog.Close
    onClosed: properties.stop()

    FileProperties {
        id: properties

        onFailed: message => dialog.errorText = message
    }

    // Un groupe de lignes sur le papier, sans carte : l'espace les sépare
    component Card: ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 8
        spacing: 8
    }

    component InfoRow: RowLayout {
        id: info

        property string label
        property string value

        visible: value !== ""
        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.preferredWidth: Theme.scaled(96)
            Layout.alignment: Qt.AlignTop
            text: info.label
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
        TextEdit {
            Layout.fillWidth: true
            text: info.value
            textFormat: TextEdit.PlainText
            readOnly: true
            selectByMouse: true
            wrapMode: TextEdit.Wrap
            color: Theme.textColor
            selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
            selectedTextColor: Theme.textColor
            font.pixelSize: Theme.scaled(13)
            Accessible.name: info.label
        }
    }

    component AccessRow: RowLayout {
        id: accessRow

        property string label
        property int who
        property int level

        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: accessRow.label
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            elide: Text.ElideRight
        }
        NComboBox {
            Layout.preferredWidth: 180
            implicitHeight: 30
            font.pixelSize: Theme.scaled(13)
            enabled: properties.editable
            model: dialog.accessLevels
            currentIndex: accessRow.level
            Accessible.name: accessRow.label
            onActivated: index => {
                dialog.errorText = ""
                properties.setAccess(accessRow.who, index)
                currentIndex = Qt.binding(() => accessRow.level)
            }
        }
    }

    contentItem: Flickable {
        id: scroll

        // La place restante dans la fenêtre, titre et bouton déduits
        implicitHeight: Math.min(body.implicitHeight, dialog.parent.height - 150)
        contentHeight: body.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: NScrollBar {}

        ColumnLayout {
            id: body

            width: scroll.width
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                NIcon {
                    name: properties.iconName
                    tint: "transparent"
                    horizontalPadding: 0
                    size: 32
                }
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: properties.name
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(17)
                    wrapMode: Text.Wrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }
            }

            Card {
                InfoRow { label: qsTr("Type"); value: properties.type }
                InfoRow { label: qsTr("Cible"); value: properties.linkTarget }
                InfoRow { label: qsTr("Emplacement"); value: properties.location }
                InfoRow { label: qsTr("Taille"); value: properties.size }
                InfoRow { label: qsTr("Contenu"); value: properties.contents }
                InfoRow { label: qsTr("Espace disque"); value: properties.freeSpace }
            }

            Card {
                visible: properties.modified !== ""
                InfoRow { label: qsTr("Modifié"); value: properties.modified }
                InfoRow { label: qsTr("Consulté"); value: properties.accessed }
                InfoRow { label: qsTr("Créé"); value: properties.created }
            }

            Card {
                visible: properties.ownerAccess >= 0

                AccessRow {
                    label: qsTr("Propriétaire (%1)").arg(properties.owner)
                    who: FileProperties.Owner
                    level: properties.ownerAccess
                }
                AccessRow {
                    label: qsTr("Groupe (%1)").arg(properties.group)
                    who: FileProperties.Group
                    level: properties.groupAccess
                }
                AccessRow {
                    label: qsTr("Autres")
                    who: FileProperties.Others
                    level: properties.otherAccess
                }
                RowLayout {
                    visible: !properties.isDirectory
                    Layout.fillWidth: true

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Exécutable comme programme")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(13)
                    }
                    NSwitch {
                        enabled: properties.editable
                        checked: properties.executable
                        Accessible.name: qsTr("Exécutable comme programme")
                        onToggled: value => {
                            dialog.errorText = ""
                            properties.setExecutable(value)
                        }
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                visible: dialog.errorText !== ""
                textFormat: Text.PlainText
                text: dialog.errorText
                color: Theme.dangerColor
                font.pixelSize: Theme.scaled(13)
                wrapMode: Text.WordWrap
            }
        }
    }
}
