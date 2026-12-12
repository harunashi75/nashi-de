pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Pdf
import NashiKit

// Panneau latéral : miniatures des pages ou sommaire du document
Rectangle {
    id: sidebar

    required property PdfDocument document
    required property int currentPage

    property int tab: 0

    signal pageRequested(int page)

    radius: Theme.radiusMedium
    color: Theme.veilColor

    PdfBookmarkModel {
        id: bookmarks
        document: sidebar.document
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Repeater {
                model: ["Pages", "Sommaire"]

                delegate: NButton {
                    required property string modelData
                    required property int index

                    Layout.fillWidth: true
                    implicitHeight: 32
                    text: modelData
                    primary: sidebar.tab === index
                    onClicked: sidebar.tab = index
                }
            }
        }

        ListView {
            id: thumbnails

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: sidebar.tab === 0
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: sidebar.document.status === PdfDocument.Ready ? sidebar.document.pageCount : 0
            currentIndex: sidebar.currentPage
            highlightFollowsCurrentItem: false
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
            ScrollBar.vertical: NScrollBar {}

            delegate: ItemDelegate {
                id: thumbnail

                required property int index
                readonly property size pageSize: sidebar.document.pagePointSize(index)

                width: thumbnails.width
                padding: 8
                Accessible.name: qsTr("Page %1").arg(index + 1)
                onClicked: sidebar.pageRequested(index)

                contentItem: Column {
                    spacing: 4

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(120, thumbnail.availableWidth)
                        height: width * thumbnail.pageSize.height / Math.max(1, thumbnail.pageSize.width)
                        color: "white"

                        PdfPageImage {
                            anchors.fill: parent
                            document: sidebar.document
                            // Qt ignore le numéro tant que l'image n'est pas chargée
                            onStatusChanged: if (status === Image.Ready && currentFrame !== thumbnail.index)
                                currentFrame = thumbnail.index
                            asynchronous: true
                            sourceSize.width: 240
                            fillMode: Image.PreserveAspectFit
                        }
                    }

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: thumbnail.index + 1
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                    }
                }

                background: Rectangle {
                    radius: Theme.radiusMenuItem
                    color: thumbnail.index === sidebar.currentPage ? Theme.accentSoftColor
                        : thumbnail.hovered ? Theme.surfaceHoverColor : "transparent"
                }
            }
        }

        TreeView {
            id: outline

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: sidebar.tab === 1 && rows > 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: bookmarks
            columnWidthProvider: () => width
            onWidthChanged: forceLayout()
            ScrollBar.vertical: NScrollBar {}

            delegate: ItemDelegate {
                id: entry

                required property int row
                required property int depth
                required property bool hasChildren
                required property bool expanded
                required property string title
                required property int page

                implicitWidth: outline.width
                padding: 8
                leftPadding: 8 + depth * 12
                Accessible.name: title

                contentItem: Row {
                    spacing: 4

                    Text {
                        width: 14
                        text: entry.hasChildren ? (entry.expanded ? "▾" : "▸") : ""
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontBody

                        TapHandler {
                            gesturePolicy: TapHandler.ReleaseWithinBounds
                            onTapped: outline.toggleExpanded(entry.row)
                        }
                    }

                    Text {
                        width: entry.availableWidth - 18
                        textFormat: Text.PlainText
                        text: entry.title
                        wrapMode: Text.Wrap
                        color: Theme.textColor
                        font.pixelSize: Theme.fontSmall
                    }
                }

                background: Rectangle {
                    radius: Theme.radiusMenuItem
                    color: entry.hovered ? Theme.surfaceHoverColor : "transparent"
                }

                onClicked: sidebar.pageRequested(page)
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: sidebar.tab === 1 && outline.rows === 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Ce document n’a pas de sommaire.")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
    }
}
