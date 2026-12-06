pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

NDialog {
    id: dialog

    property url target
    property string itemName
    property var applications: []
    property string chosen: ""
    readonly property var matches: applications.filter(app =>
        app.name.toLowerCase().includes(filter.text.trim().toLowerCase()))
    // « Ouvrir » ne vaut que pour une application visible dans la liste
    readonly property bool ready: matches.some(app => app.id === chosen)

    function show(url, name) {
        target = url
        itemName = name
        applications = FileActions.applicationsFor(url)
        filter.text = ""
        chosen = applications.length > 0 && applications[0].recommended ? applications[0].id : ""
        remember.checked = false
        open()
        list.positionViewAtBeginning()
    }

    function launch() {
        if (!ready)
            return
        FileActions.openWith(target, chosen, remember.checked)
        close()
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 400)
    modal: true
    title: qsTr("Ouvrir « %1 » avec…").arg(itemName)
    standardButtons: Dialog.Open | Dialog.Cancel
    onOpened: filter.forceActiveFocus()
    // Le bouton Ouvrir suit le choix en cours
    onReadyChanged: standardButton(Dialog.Open).enabled = ready
    onAboutToShow: standardButton(Dialog.Open).enabled = ready
    onAccepted: {
        if (ready)
            FileActions.openWith(target, chosen, remember.checked)
    }

    contentItem: ColumnLayout {
        spacing: 10

        NTextField {
            id: filter

            Layout.fillWidth: true
            placeholderText: qsTr("Rechercher une application…")
            Accessible.name: placeholderText
            onAccepted: dialog.launch()
        }

        Rectangle {
            Layout.fillWidth: true
            // La place restante dans la fenêtre
            implicitHeight: Math.max(80, Math.min(300, dialog.parent.height - 250))
            radius: Theme.radiusControl
            color: Theme.surfaceColor

            ListView {
                id: list

                anchors.fill: parent
                anchors.margins: 6
                clip: true
                spacing: 2
                boundsBehavior: Flickable.StopAtBounds
                model: dialog.matches
                ScrollBar.vertical: NScrollBar {}

                delegate: ItemDelegate {
                    id: row

                    required property var modelData
                    required property int index
                    readonly property bool selected: dialog.chosen === modelData.id
                    // Titre du groupe au-dessus de sa première application
                    readonly property bool groupStart: index === 0
                        || dialog.matches[index - 1]?.recommended !== modelData.recommended

                    width: list.width
                    padding: 0
                    Accessible.name: modelData.name
                    onClicked: dialog.chosen = modelData.id
                    onDoubleClicked: {
                        dialog.chosen = modelData.id
                        dialog.launch()
                    }

                    contentItem: Column {
                        Text {
                            visible: row.groupStart
                            text: row.modelData.recommended ? qsTr("Recommandées") : qsTr("Autres applications")
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                            leftPadding: 10
                            topPadding: 4
                            bottomPadding: 4
                        }
                        Rectangle {
                            width: parent.width
                            height: 36
                            radius: Theme.radiusMenuItem
                            color: row.selected ? Theme.accentColor
                                : row.hovered ? Theme.surfaceHoverColor : "transparent"
                            border.width: row.visualFocus ? 2 : 0
                            border.color: Theme.textColor

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                NIcon {
                                    name: row.modelData.icon
                                    tint: "transparent"
                                    horizontalPadding: 0
                                    size: 22
                                }
                                Text {
                                    Layout.fillWidth: true
                                    textFormat: Text.PlainText
                                    text: row.modelData.name
                                    color: row.selected ? Theme.inkColor : Theme.textColor
                                    font.pixelSize: 13
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                    background: Item {}
                }

                Text {
                    anchors.centerIn: parent
                    visible: list.count === 0
                    text: qsTr("Aucune application")
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: rememberRow.implicitHeight + 16
            radius: Theme.radiusControl
            color: Theme.surfaceColor

            RowLayout {
                id: rememberRow

                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Toujours utiliser pour ce type de fichier")
                    color: Theme.textColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
                NSwitch {
                    id: remember

                    Accessible.name: qsTr("Toujours utiliser pour ce type de fichier")
                    onToggled: value => checked = value
                }
            }
        }
    }
}
