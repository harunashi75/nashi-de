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
    property alias directory: directory
    property alias selectedIndex: grid.currentIndex
    readonly property url selectedUrl: grid.currentItem ? grid.currentItem.fileUrl : ""
    readonly property string selectedName: grid.currentItem ? grid.currentItem.fileName : ""
    signal activated()
    signal contextRequested(url file, string name, bool isDirectory, real x, real y)
    signal error(string message)

    radius: 21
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
        anchors.margins: 9
        spacing: 7

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                Layout.preferredWidth: 31
                Layout.preferredHeight: 31
                radius: 10
                color: Theme.accentSoftColor

                NIcon {
                    anchors.centerIn: parent
                    name: "folder-symbolic"
                    tint: Theme.accentTextColor
                    size: 16
                }
            }

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: directory.title
                color: Theme.textColor
                elide: Text.ElideRight
                font.weight: Font.DemiBold
                font.pixelSize: 13
            }

            FilesButton {
                implicitHeight: 30
                text: "↑"
                ToolTip.text: "Dossier parent"
                Accessible.name: ToolTip.text
                enabled: directory.canGoUp

                onClicked: {
                    pane.activated()
                    directory.goUp()
                }
            }

            TapHandler {
                onTapped: pane.activated()
            }
        }

        GridView {
            id: grid

            Layout.fillWidth: true
            Layout.fillHeight: true
            cellWidth: width / Math.max(1, Math.floor(width / 112))
            cellHeight: 88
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
                    radius: 16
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
                            size: 31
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
                    }
                    onDoubleTapped: {
                        pane.activated()
                        grid.currentIndex = entry.index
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

            Text {
                anchors.centerIn: parent
                width: parent.width - 16
                visible: grid.count === 0
                text: directory.search.trim() === "" ? "Dossier vide" : "Aucun résultat"
                color: Theme.mutedTextColor
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }
}
