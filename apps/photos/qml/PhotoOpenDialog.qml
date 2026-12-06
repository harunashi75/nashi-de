pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiPhotos

// Sélecteur de fichiers Nashi : dossiers et images
NDialog {
    id: dialog

    property url folder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
    readonly property string path: folders.path(folder)

    signal fileChosen(url file)

    readonly property var places: [
        { name: qsTr("Accueil"), glyph: "home", url: StandardPaths.writableLocation(StandardPaths.HomeLocation) },
        { name: qsTr("Bureau"), glyph: "desktop", url: StandardPaths.writableLocation(StandardPaths.DesktopLocation) },
        { name: qsTr("Images"), glyph: "pictures", url: StandardPaths.writableLocation(StandardPaths.PicturesLocation) },
        { name: qsTr("Documents"), glyph: "documents", url: StandardPaths.writableLocation(StandardPaths.DocumentsLocation) },
        { name: qsTr("Téléchargements"), glyph: "download", url: StandardPaths.writableLocation(StandardPaths.DownloadLocation) },
        // Racine : donne aussi accès aux clés USB (/run/media)
        { name: qsTr("Ordinateur"), glyph: "drive", url: "file:///" }
    ]

    function go(url) {
        filter.text = ""
        folder = url
        refresh()
        list.forceActiveFocus()
    }

    function goUp() {
        if (path !== "/")
            go(folders.parentFolder(folder))
    }

    function activate(url, isFolder) {
        if (isFolder) {
            go(url)
            return
        }
        close()
        fileChosen(url)
    }

    function activateCurrent() {
        const item = list.currentItem
        if (item)
            activate(item.modelData.url, item.modelData.isDir)
    }

    title: qsTr("Ouvrir une image")
    modal: true
    focus: true
    onOpened: go(folder)

    PhotoFolder { id: folders }

    // Relu à chaque ouverture, changement de dossier ou de filtre
    function refresh() {
        list.model = folders.entries(folder, filter.text)
        list.currentIndex = 0
    }

    contentItem: RowLayout {
        spacing: 10

        ColumnLayout {
            Layout.preferredWidth: 150
            Layout.fillWidth: false
            Layout.alignment: Qt.AlignTop
            spacing: 4

            Repeater {
                model: dialog.places

                delegate: ItemDelegate {
                    id: place

                    required property var modelData
                    readonly property bool current: modelData.url.toString() === dialog.folder.toString()

                    Layout.fillWidth: true
                    padding: 8
                    Accessible.name: modelData.name
                    onClicked: dialog.go(modelData.url)

                    contentItem: Row {
                        spacing: 8

                        NIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            source: "qrc:/qt/qml/NashiKit/icons/place-" + place.modelData.glyph + ".svg"
                            tint: Theme.accentTextColor
                            size: 16
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: place.modelData.name
                            color: Theme.textColor
                            font.pixelSize: Theme.fontSmall
                        }
                    }

                    background: Rectangle {
                        radius: Theme.radiusMenuItem
                        color: place.current ? Theme.accentSoftColor
                            : place.hovered ? Theme.surfaceHoverColor : "transparent"
                        border.width: place.visualFocus ? 2 : 0
                        border.color: Theme.accentTextColor
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                NButton {
                    text: "↑"
                    enabled: dialog.path !== "/"
                    Accessible.name: qsTr("Dossier parent")
                    onClicked: dialog.goUp()
                }

                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    elide: Text.ElideLeft
                    text: dialog.path
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                }

                NTextField {
                    id: filter

                    Layout.preferredWidth: 150
                    placeholderText: qsTr("Filtrer")
                    Accessible.name: qsTr("Filtrer par nom")
                    onTextChanged: dialog.refresh()
                    onAccepted: dialog.activateCurrent()
                    Keys.onDownPressed: list.forceActiveFocus()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.radiusMedium
                color: Theme.surfaceColor

                ListView {
                    id: list

                    anchors.fill: parent
                    anchors.margins: 6
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    ScrollBar.vertical: NScrollBar {}

                    Keys.onReturnPressed: dialog.activateCurrent()
                    Keys.onEnterPressed: dialog.activateCurrent()
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Backspace) {
                            dialog.goUp()
                            event.accepted = true
                        }
                    }

                    delegate: ItemDelegate {
                        id: row

                        required property int index
                        required property var modelData

                        width: list.width
                        padding: 8
                        Accessible.name: modelData.name
                        // Un clic ouvre un dossier ou sélectionne l’image
                        onClicked: {
                            list.currentIndex = index
                            if (modelData.isDir)
                                dialog.go(modelData.url)
                        }
                        onDoubleClicked: if (!modelData.isDir) dialog.activate(modelData.url, false)

                        contentItem: Row {
                            spacing: 10

                            Item {
                                width: 32
                                height: 24
                                anchors.verticalCenter: parent.verticalCenter

                                NIcon {
                                    anchors.centerIn: parent
                                    visible: thumbnail.status !== Image.Ready
                                    source: "qrc:/qt/qml/NashiKit/icons/"
                                        + (row.modelData.isDir ? "place-folder" : "app-photos") + ".svg"
                                    tint: Theme.accentTextColor
                                    size: 18
                                }
                                Image {
                                    id: thumbnail

                                    anchors.fill: parent
                                    source: row.modelData.isDir ? "" : row.modelData.url
                                    sourceSize: Qt.size(64, 48)
                                    fillMode: Image.PreserveAspectCrop
                                    clip: true
                                    asynchronous: true
                                    autoTransform: true
                                }
                            }
                            Text {
                                width: row.availableWidth - 42
                                anchors.verticalCenter: parent.verticalCenter
                                textFormat: Text.PlainText
                                elide: Text.ElideMiddle
                                text: row.modelData.name
                                color: Theme.textColor
                                font.pixelSize: Theme.fontBody
                            }
                        }

                        background: Rectangle {
                            radius: Theme.radiusMenuItem
                            color: row.ListView.isCurrentItem ? Theme.accentSoftColor
                                : row.hovered ? Theme.surfaceHoverColor : "transparent"
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    visible: list.count === 0
                    text: qsTr("Aucun dossier ni image ici")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                }
            }
        }
    }

    footer: Item {
        implicitHeight: buttons.implicitHeight + 16

        Row {
            id: buttons

            anchors.right: parent.right
            anchors.rightMargin: 20
            spacing: 8

            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: qsTr("Ouvrir")
                enabled: list.count > 0
                onClicked: dialog.activateCurrent()
            }
        }
    }
}
