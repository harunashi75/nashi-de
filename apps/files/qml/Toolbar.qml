pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

// Barre du haut : recherche, chemin du dossier actif et nombre de vues
RowLayout {
    id: toolbar

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    // Un champ a le focus : les raccourcis des fichiers se taisent
    readonly property bool editing: address.activeFocus || search.activeFocus

    function focusAddress() {
        address.forceActiveFocus()
        address.selectAll()
    }

    function focusSearch() {
        search.forceActiveFocus()
        search.selectAll()
    }

    spacing: toolbar.host.compact ? 5 : 10

    component PathButton: FilesButton {
        quiet: true
        implicitWidth: toolbar.host.compact ? 28 : 34
        implicitHeight: 31
        Accessible.name: ToolTip.text
    }

    // Dossiers du chemin, ouverts par le ›
    NMenu {
        id: crumbMenu

        height: Math.min(implicitHeight, 360)

        Repeater {
            model: toolbar.host.crumbs

            delegate: NMenuItem {
                required property var modelData
                required property int index

                text: modelData.name
                checkable: true
                checked: index === toolbar.host.crumbs.length - 1
                onTriggered: toolbar.host.directory.openPath(modelData.path)
            }
        }
    }

    NTextField {
        id: search

        Layout.preferredWidth: toolbar.host.compact ? 95 : 160
        Layout.maximumWidth: toolbar.host.compact ? 95 : 160
        implicitHeight: 38
        leftPadding: 12
        rightPadding: 8
        placeholderText: qsTr("Rechercher…")
        Accessible.name: qsTr("Rechercher dans le dossier actif")
        text: toolbar.host.directory ? toolbar.host.directory.search : ""
        onTextEdited: {
            if (toolbar.host.directory)
                toolbar.host.directory.search = text
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.minimumWidth: 100
        implicitHeight: Theme.controlHeight
        radius: Theme.radiusControl
        color: Theme.surfaceColor

        RowLayout {
            anchors.fill: parent
            anchors.margins: 3
            spacing: 1

            PathButton {
                text: "‹"
                fontSize: 22
                textLift: 4
                ToolTip.text: qsTr("Précédent")
                enabled: !!toolbar.host.directory && toolbar.host.directory.canGoBack
                onClicked: toolbar.host.directory.goBack()
            }

            PathButton {
                text: "›"
                fontSize: 22
                textLift: 4
                ToolTip.text: qsTr("Suivant")
                enabled: !!toolbar.host.directory && toolbar.host.directory.canGoForward
                onClicked: toolbar.host.directory.goForward()
            }

            NTextField {
                id: address

                Layout.fillWidth: true
                Layout.minimumWidth: 0
                implicitHeight: 32
                leftPadding: 5
                rightPadding: 5
                Accessible.name: qsTr("Chemin du dossier actif")
                selectByMouse: true
                background: null
                text: toolbar.host.directory ? toolbar.host.directory.path : ""
                color: crumbBar.visible ? "transparent" : Theme.textColor

                // Dossier courant seul ; le › ouvre la liste des dossiers du chemin
                Item {
                    id: crumbBar

                    anchors.fill: parent
                    visible: !address.activeFocus && toolbar.host.crumbs.length > 0

                    // Clic sur le nom ou dans le vide : saisir un chemin
                    TapHandler {
                        onTapped: {
                            address.forceActiveFocus()
                            address.selectAll()
                        }
                    }

                    FilesButton {
                        id: crumbArrow

                        anchors.left: parent.left
                        height: parent.height
                        quiet: true
                        implicitWidth: 24
                        radius: Theme.radiusMenuItem
                        text: "›"
                        fontSize: 18
                        textLift: 3
                        Accessible.name: qsTr("Dossiers du chemin")
                        ToolTip.text: qsTr("Dossiers parents")
                        onClicked: crumbMenu.popup(crumbArrow, 0, crumbArrow.height + 4)
                    }

                    Text {
                        anchors.left: crumbArrow.right
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        textFormat: Text.PlainText
                        text: toolbar.host.crumbs.length > 0 ? toolbar.host.crumbs[toolbar.host.crumbs.length - 1].name : ""
                        color: Theme.textColor
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        elide: Text.ElideMiddle
                    }
                }

                function restorePath() {
                    text = Qt.binding(() => toolbar.host.directory ? toolbar.host.directory.path : "")
                    focus = false
                }

                onAccepted: {
                    if (toolbar.host.directory)
                        toolbar.host.directory.openPath(text)
                    restorePath()
                }
                Keys.onEscapePressed: restorePath()
            }

            PathButton {
                text: "+"
                ToolTip.text: qsTr("Nouveau dossier")
                enabled: toolbar.host.fileFolder && !FileActions.busy
                onClicked: toolbar.host.newEntry(toolbar.host.directory.folder, false)
            }
        }
    }

    Rectangle {
        implicitWidth: viewButtons.implicitWidth + 6
        implicitHeight: Theme.controlHeight
        radius: Theme.radiusControl
        color: Theme.surfaceColor

      Row {
        id: viewButtons

        anchors.centerIn: parent
        spacing: 2

        Repeater {
            model: 4

            delegate: FilesButton {
                id: layoutButton

                required property int index

                text: index + 1
                implicitWidth: toolbar.host.compact ? 28 : 36
                implicitHeight: 32
                radius: Theme.radiusMenuItem
                quiet: true
                selected: toolbar.host.paneCount === index + 1
                Accessible.checkable: true
                Accessible.checked: selected
                Accessible.name: index === 0 ? qsTr("Une vue") : qsTr("%n vue(s)", "", index + 1)
                ToolTip.text: Accessible.name
                onClicked: toolbar.host.setPaneCount(index + 1)

                contentItem: Item {
                    Row {
                        anchors.centerIn: parent
                        spacing: toolbar.host.compact ? 3 : 5

                        Item {
                            id: gridGlyph

                            width: toolbar.host.compact ? 13 : 17
                            height: 14
                            anchors.verticalCenter: parent.verticalCenter
                            readonly property color stroke: layoutButton.selected ? Theme.inkColor : Theme.textColor

                            Rectangle {
                                anchors.fill: parent
                                radius: 2
                                color: "transparent"
                                border.color: gridGlyph.stroke
                            }
                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.top: parent.top
                                anchors.bottom: parent.bottom
                                width: 1
                                visible: layoutButton.index > 0
                                color: gridGlyph.stroke
                            }
                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.right: parent.right
                                width: layoutButton.index === 2 ? parent.width / 2 : parent.width
                                height: 1
                                visible: layoutButton.index >= 2
                                color: gridGlyph.stroke
                            }
                        }
                    }
                }
            }
        }
    }
    }
}
