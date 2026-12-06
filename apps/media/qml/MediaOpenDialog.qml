pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiMedia

// Sélecteur de fichiers Nashi : dossiers et médias
NDialog {
    id: dialog

    // Choix d'un fichier de sous-titres plutôt que d'un média
    property bool subtitles: false
    property url folder: StandardPaths.writableLocation(StandardPaths.MusicLocation)
    readonly property string path: folders.path(folder)

    // Un fichier, ou un dossier entier à ajouter
    signal chosen(url file)

    readonly property var places: [
        { name: qsTr("Accueil"), glyph: "home", url: StandardPaths.writableLocation(StandardPaths.HomeLocation) },
        { name: qsTr("Bureau"), glyph: "desktop", url: StandardPaths.writableLocation(StandardPaths.DesktopLocation) },
        { name: qsTr("Musique"), glyph: "music", url: StandardPaths.writableLocation(StandardPaths.MusicLocation) },
        { name: qsTr("Vidéos"), glyph: "videos", url: StandardPaths.writableLocation(StandardPaths.MoviesLocation) },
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
        chosen(url)
    }

    function activateCurrent() {
        const item = list.currentItem
        if (item)
            activate(item.modelData.url, item.modelData.isDir)
    }

    title: subtitles ? qsTr("Ajouter des sous-titres") : qsTr("Ouvrir un média")
    modal: true
    focus: true
    onOpened: go(folder)

    MediaFolder { id: folders }

    // Relu à chaque ouverture, changement de dossier ou de filtre
    function refresh() {
        list.model = folders.entries(folder, filter.text, subtitles)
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
                        // Un clic ouvre un dossier ou sélectionne le fichier
                        onClicked: {
                            list.currentIndex = index
                            if (modelData.isDir)
                                dialog.go(modelData.url)
                        }
                        onDoubleClicked: if (!modelData.isDir) dialog.activate(modelData.url, false)

                        contentItem: Row {
                            spacing: 10

                            NIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                source: "qrc:/qt/qml/NashiKit/icons/"
                                    + (row.modelData.isDir ? "place-folder"
                                        : row.modelData.isSubtitle ? "file-text"
                                        : row.modelData.isAudio ? "file-audio" : "file-video") + ".svg"
                                tint: Theme.accentTextColor
                                size: 18
                            }
                            Text {
                                width: row.availableWidth - 28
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
                    text: dialog.subtitles ? qsTr("Aucun dossier ni sous-titre ici") : qsTr("Aucun dossier ni média ici")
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
                visible: !dialog.subtitles
                text: qsTr("Ajouter ce dossier")
                onClicked: {
                    dialog.close()
                    dialog.chosen(dialog.folder)
                }
            }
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
