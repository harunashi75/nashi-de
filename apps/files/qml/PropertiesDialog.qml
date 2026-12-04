pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

NDialog {
    id: dialog

    property string errorText: ""
    readonly property var accessLevels: ["Aucun accès", "Lecture seule", "Lecture et écriture"]

    function show(urls) {
        errorText = ""
        properties.load(urls)
        scroll.contentY = 0
        open()
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 430)
    modal: true
    title: "Propriétés"
    standardButtons: Dialog.Close
    onClosed: properties.stop()
    Component.onCompleted: standardButton(Dialog.Close).text = "Fermer"

    FileProperties {
        id: properties

        onFailed: message => dialog.errorText = message
    }

    component Card: Rectangle {
        default property alias rows: column.data

        Layout.fillWidth: true
        implicitHeight: column.implicitHeight + 24
        radius: Theme.radiusControl
        color: Theme.surfaceColor

        ColumnLayout {
            id: column

            anchors.fill: parent
            anchors.margins: 12
            spacing: 8
        }
    }

    component InfoRow: RowLayout {
        id: info

        property string label
        property string value

        visible: value !== ""
        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.preferredWidth: 96
            Layout.alignment: Qt.AlignTop
            text: info.label
            color: Theme.mutedTextColor
            font.pixelSize: 12
        }
        TextEdit {
            Layout.fillWidth: true
            text: info.value
            textFormat: TextEdit.PlainText
            readOnly: true
            selectByMouse: true
            wrapMode: TextEdit.Wrap
            color: Theme.textColor
            selectionColor: Theme.accentColor
            selectedTextColor: Theme.inkColor
            font.pixelSize: 12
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
            color: Theme.textColor
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        NComboBox {
            Layout.preferredWidth: 180
            implicitHeight: 30
            font.pixelSize: 12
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
                    readonly property string glyph: {
                        const kind = /^(text|image|audio|video)-/.exec(properties.iconName)
                        return properties.isDirectory ? "place-folder"
                            : /zip|tar|compress|archive|package|-7z|-rar/.test(properties.iconName) ? "file-archive"
                            : kind ? "file-" + kind[1] : "file-generic"
                    }

                    source: "qrc:/qt/qml/NashiKit/icons/" + glyph + ".svg"
                    tint: Theme.accentTextColor
                    horizontalPadding: 0
                    size: 40
                }
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: properties.name
                    color: Theme.textColor
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }
            }

            Card {
                InfoRow { label: "Type"; value: properties.type }
                InfoRow { label: "Cible"; value: properties.linkTarget }
                InfoRow { label: "Emplacement"; value: properties.location }
                InfoRow { label: "Taille"; value: properties.size }
                InfoRow { label: "Contenu"; value: properties.contents }
                InfoRow { label: "Espace disque"; value: properties.freeSpace }
            }

            Card {
                visible: properties.modified !== ""
                InfoRow { label: "Modifié"; value: properties.modified }
                InfoRow { label: "Consulté"; value: properties.accessed }
                InfoRow { label: "Créé"; value: properties.created }
            }

            Card {
                visible: properties.ownerAccess >= 0

                AccessRow {
                    label: "Propriétaire (" + properties.owner + ")"
                    who: FileProperties.Owner
                    level: properties.ownerAccess
                }
                AccessRow {
                    label: "Groupe (" + properties.group + ")"
                    who: FileProperties.Group
                    level: properties.groupAccess
                }
                AccessRow {
                    label: "Autres"
                    who: FileProperties.Others
                    level: properties.otherAccess
                }
                RowLayout {
                    visible: !properties.isDirectory
                    Layout.fillWidth: true

                    Text {
                        Layout.fillWidth: true
                        text: "Exécutable comme programme"
                        color: Theme.textColor
                        font.pixelSize: 12
                    }
                    NSwitch {
                        enabled: properties.editable
                        checked: properties.executable
                        Accessible.name: "Exécutable comme programme"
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
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
    }
}
