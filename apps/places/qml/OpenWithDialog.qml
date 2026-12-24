pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiPlaces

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

        // Les applications en mots sur le papier : la choisie à l'encre,
        // précédée d'un point de lumière
        Item {
            Layout.fillWidth: true
            // La place restante dans la fenêtre
            implicitHeight: Math.max(80, Math.min(300, dialog.parent.height - 250))

            ListView {
                id: list

                anchors.fill: parent
                clip: true
                spacing: 0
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
                            text: row.modelData.recommended ? qsTr("recommandées") : qsTr("autres applications")
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall
                            topPadding: row.index === 0 ? 0 : 10
                            bottomPadding: 4
                        }
                        Item {
                            width: parent.width
                            height: 34

                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 5
                                height: 5
                                radius: 2.5
                                color: Theme.accentTextColor
                                visible: row.selected
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: row.hovered && !row.selected ? 18 : 14
                                anchors.rightMargin: 4
                                spacing: 10

                                Behavior on anchors.leftMargin { NumberAnimation { duration: Theme.motionFast } }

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
                                    color: row.selected || row.hovered || row.visualFocus
                                        ? Theme.textColor : Theme.mutedTextColor
                                    font.pixelSize: Theme.scaled(13)
                                    font.underline: row.visualFocus
                                    elide: Text.ElideRight

                                    Behavior on color { ColorAnimation { duration: Theme.motionFast } }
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
                    font.pixelSize: Theme.scaled(13)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4

            Text {
                Layout.fillWidth: true
                text: qsTr("Toujours utiliser pour ce type de fichier")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(13)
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
