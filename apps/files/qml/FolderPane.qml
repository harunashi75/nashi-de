pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

Rectangle {
    id: pane

    required property url initialFolder
    property bool activePane: false
    property bool canClose: false
    property bool compact: false
    property alias directory: directory
    property alias selectedIndex: grid.currentIndex
    readonly property url selectedUrl: grid.currentItem ? grid.currentItem.fileUrl : ""
    readonly property string selectedName: grid.currentItem ? grid.currentItem.fileName : ""
    signal activated()
    signal closeRequested()
    signal contextRequested(url file, string name, bool isDirectory, real x, real y)
    signal error(string message)

    radius: 20
    color: Theme.panelColor
    border.width: activePane ? 2 : 1
    border.color: activePane ? Theme.accentColor : Theme.borderColor

    function openSelection() {
        if (!grid.currentItem)
            return
        if (grid.currentItem.isDirectory)
            directory.openFolder(grid.currentItem.fileUrl)
        else
            FileActions.openFile(grid.currentItem.fileUrl)
    }

    DirectoryModel {
        id: directory

        Component.onCompleted: openFolder(pane.initialFolder)
        onLocationChanged: {
            grid.currentIndex = -1
            grid.positionViewAtBeginning()
        }
        onModelReset: grid.currentIndex = -1
        onFailed: message => pane.error(message)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: pane.compact ? 5 : 8
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 5
                textFormat: Text.PlainText
                text: directory.folder.toString() === FileActions.home.toString() ? "Accueil" : directory.path
                color: pane.activePane ? Theme.textColor : Theme.mutedTextColor
                elide: Text.ElideMiddle
                font.weight: Font.Medium
                font.pixelSize: 12
                ToolTip.text: directory.path
                ToolTip.visible: headingHover.hovered && truncated
                ToolTip.delay: 500

                HoverHandler { id: headingHover }
            }

            FilesButton {
                visible: pane.canClose
                implicitWidth: 25
                implicitHeight: 24
                quiet: true
                text: "×"
                ToolTip.text: "Fermer cette vue"
                Accessible.name: ToolTip.text
                onClicked: pane.closeRequested()
            }

            TapHandler {
                onTapped: pane.activated()
            }
        }

        GridView {
            id: grid

            Layout.fillWidth: true
            Layout.fillHeight: true
            cellWidth: width / Math.max(1, Math.floor(width / (pane.compact ? 72 : 96)))
            cellHeight: 66
            clip: true
            currentIndex: -1
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; width: 6 }

            TapHandler {
                onTapped: {
                    pane.activated()
                    grid.forceActiveFocus()
                }
            }

            Keys.onReturnPressed: pane.openSelection()
            Keys.onEnterPressed: pane.openSelection()
            Keys.onMenuPressed: {
                if (!grid.currentItem)
                    return
                const point = grid.currentItem.mapToItem(pane, grid.currentItem.width / 2, 24)
                pane.contextRequested(pane.selectedUrl, pane.selectedName, grid.currentItem.isDirectory, point.x, point.y)
            }

            model: directory

            delegate: Item {
                id: entry

                required property int index
                required property string fileName
                required property url fileUrl
                required property bool isDirectory
                required property string iconName

                width: grid.cellWidth
                height: grid.cellHeight

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 13
                    color: grid.currentIndex === entry.index ? Theme.accentSoftColor
                        : pointer.hovered ? Theme.surfaceHoverColor : Theme.surfaceColor
                    border.width: grid.currentIndex === entry.index ? 1 : 0
                    border.color: Theme.accentColor

                    ColumnLayout {
                        anchors.centerIn: parent
                        width: parent.width - 12
                        spacing: 5

                        NIcon {
                            Layout.alignment: Qt.AlignHCenter
                            name: entry.iconName
                            tint: "transparent"
                            size: 24
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            textFormat: Text.PlainText
                            text: entry.fileName
                            color: Theme.textColor
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                        }
                    }
                }

                Accessible.role: Accessible.ListItem
                Accessible.name: fileName
                Accessible.selected: grid.currentIndex === index
                Accessible.onPressAction: {
                    pane.activated()
                    grid.currentIndex = index
                    pane.openSelection()
                }

                HoverHandler {
                    id: pointer
                    cursorShape: Qt.PointingHandCursor
                }

                TapHandler {
                    onTapped: {
                        pane.activated()
                        grid.currentIndex = entry.index
                        grid.forceActiveFocus()
                        pane.openSelection()
                    }
                }

                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: function(eventPoint) {
                        pane.activated()
                        grid.currentIndex = entry.index
                        grid.forceActiveFocus()
                        const point = entry.mapToItem(pane, eventPoint.position.x, eventPoint.position.y)
                        pane.contextRequested(entry.fileUrl, entry.fileName, entry.isDirectory, point.x, point.y)
                    }
                }
            }

        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 5
            text: grid.count > 0 ? (grid.count + (grid.count === 1 ? " élément" : " éléments"))
                : (directory.search.trim() === "" ? "0 élément · Dossier vide" : "0 élément · Aucun résultat")
            color: Theme.mutedTextColor
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }
}
