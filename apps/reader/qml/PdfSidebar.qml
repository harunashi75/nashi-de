pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Pdf
import NashiKit

// Le côté du document, en Calme : deux mots (« pages », « sommaire »), les
// pages en petit sur le papier, la courante soulignée d'un trait de lumière ;
// le sommaire en lignes de texte.
Rectangle {
    id: sidebar

    required property PdfDocument document
    required property int currentPage

    property int tab: 0

    signal pageRequested(int page)

    color: "transparent"

    // Un trait fin le sépare de la page
    Rectangle {
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
        width: 1
        color: Theme.lineColor
    }

    PdfBookmarkModel {
        id: bookmarks
        document: sidebar.document
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        Row {
            Layout.leftMargin: 8
            Layout.topMargin: 4
            Layout.bottomMargin: 6
            spacing: 22

            Repeater {
                model: [qsTr("pages"), qsTr("sommaire")]

                delegate: Text {
                    id: tabWord

                    required property string modelData
                    required property int index
                    readonly property bool on: sidebar.tab === index

                    text: modelData
                    color: on || tabPress.lit ? Theme.textColor : Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall

                    NPress { id: tabPress; role: Accessible.PageTab; onClicked: sidebar.tab = tabWord.index }

                    Rectangle {
                        anchors { left: parent.left; right: parent.right; top: parent.bottom; topMargin: 3 }
                        height: 1
                        visible: tabWord.on
                        color: Theme.accentColor
                    }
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
                        opacity: thumbnail.index === sidebar.currentPage || thumbnail.hovered || thumbnail.visualFocus ? 1 : 0.6
                        Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }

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
                        color: thumbnail.index === sidebar.currentPage ? Theme.accentColor : Theme.subtleTextColor
                        font.pixelSize: Theme.fontCaption
                        font.underline: thumbnail.visualFocus
                    }
                }

                background: Item {}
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
                        color: Theme.subtleTextColor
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
                        color: entry.hovered || entry.visualFocus ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                        font.underline: entry.visualFocus
                    }
                }

                background: Item {}

                onClicked: sidebar.pageRequested(page)
                // Droite déplie le chapitre, gauche le replie
                Keys.onRightPressed: if (hasChildren && !expanded) outline.expand(row)
                Keys.onLeftPressed: if (hasChildren && expanded) outline.collapse(row)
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
