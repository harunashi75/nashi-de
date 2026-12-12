pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Section « fond d'écran » de la page Apparence : Nashi Flow (animé) ou une
// image. Appliqué tout de suite au bureau.
ColumnLayout {
    id: page

    spacing: 10

    readonly property string current: ThemeManager.wallpaper

    readonly property int tileWidth: 196
    readonly property int tileHeight: 118

    // Vignette sélectionnable
    component Tile: Rectangle {
        id: tile

        property bool selected: false
        property string label: ""

        signal picked()

        default property alias preview: previewItem.data

        width: page.tileWidth
        height: page.tileHeight + (label !== "" ? 26 : 0)

        radius: Theme.radiusMedium
        color: "transparent"

        Rectangle {
            id: frame

            width: parent.width
            height: page.tileHeight

            radius: Theme.radiusMedium
            color: Theme.cardColor

            border.width: tile.selected ? 3 : 1
            border.color: tile.selected ? Theme.accentColor : Theme.hairlineColor

            // Aperçu arrondi : masqué par un rectangle aux mêmes coins
            Item {
                id: previewItem

                anchors.fill: parent
                anchors.margins: tile.selected ? 3 : 1

                // Rendu logiciel : pas d'effet de masque, l'aperçu reste
                // visible avec des coins droits
                layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software
                layer.effect: MultiEffect {
                    maskEnabled: true
                    maskSource: previewMask
                    maskThresholdMin: 0.5
                    maskSpreadAtMin: 1.0
                }
            }

            Rectangle {
                id: previewMask

                anchors.fill: previewItem

                radius: frame.radius - previewItem.anchors.margins
                visible: false
                layer.enabled: true
                layer.smooth: true
            }

            Rectangle {
                visible: tile.selected

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 8

                width: 22
                height: 22
                radius: 11

                color: Theme.accentColor

                Text {
                    anchors.centerIn: parent
                    text: "✓"
                    color: Theme.inkColor
                    font.pixelSize: 12
                    font.weight: Font.Bold
                }
            }
        }

        Text {
            anchors.top: frame.bottom
            anchors.topMargin: 6
            width: parent.width

            visible: tile.label !== ""
            text: tile.label
            color: tile.selected ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: 12
            font.weight: tile.selected ? Font.DemiBold : Font.Normal
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
        }

        transform: Translate {
            y: tileMouse.containsMouse && !tile.selected ? -3 : 0

            Behavior on y {
                NumberAnimation {
                    duration: 180 * Theme.motionScale
                    easing.type: Easing.OutCubic
                }
            }
        }

        MouseArea {
            id: tileMouse

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: tile.picked()
        }
    }

    // ============================================================
    // Nashi Flow
    // ============================================================

    SectionLabel {
        text: qsTr("Nashi Flow (animé)")
    }

    // Aperçus fixes, avec le fond qui sert aussi de secours
    Flow {
        Layout.fillWidth: true
        spacing: 14

        Repeater {
            model: [
                { value: "", label: qsTr("Selon le thème"), light: !Theme.darkMode },
                { value: "flow:dark", label: qsTr("Sombre"), light: false },
                { value: "flow:light", label: qsTr("Clair"), light: true }
            ]

            delegate: Tile {
                id: flow

                required property var modelData

                label: modelData.label
                selected: page.current === modelData.value
                onPicked: ThemeManager.wallpaper = modelData.value

                NWallpaper {
                    anchors.fill: parent
                    light: flow.modelData.light
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 6
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: qsTr("Le ciel suit l’heure")
                color: Theme.textColor
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Aube, jour, soir et nuit. Il remplace alors le choix clair ou sombre.")
                color: Theme.mutedTextColor
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        NSwitch {
            checked: ThemeManager.skyFollowsHour
            onToggled: value => ThemeManager.skyFollowsHour = value
            Accessible.name: qsTr("Le ciel suit l’heure")
        }
    }

    // ============================================================
    // Images
    // ============================================================

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 14

        SectionLabel {
            Layout.topMargin: 0
            Layout.fillWidth: true

            text: qsTr("Images")
        }

        NButton {
            text: qsTr("Choisir une image…")
            iconName: "document-open-symbolic"
            onClicked: fileDialog.openFor("open", "")
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 14

        // Image choisie hors de la bibliothèque : affichée en premier
        Tile {
            readonly property bool custom: page.current !== ""
                && !page.current.startsWith("flow:")
                && !WallpaperLibrary.images.some(i => i.path === page.current)

            visible: custom
            selected: true
            label: page.current.split("/").pop()

            Image {
                anchors.fill: parent
                source: parent.parent.custom ? "file://" + page.current : ""
                sourceSize: Qt.size(page.tileWidth * 2, page.tileHeight * 2)
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }
        }

        Repeater {
            model: WallpaperLibrary.images

            delegate: Tile {
                id: imageTile

                required property var modelData

                label: modelData.name
                selected: page.current === modelData.path

                onPicked: ThemeManager.wallpaper = modelData.path

                Image {
                    anchors.fill: parent

                    source: "file://" + imageTile.modelData.path
                    sourceSize: Qt.size(page.tileWidth * 2, page.tileHeight * 2)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true

        visible: WallpaperLibrary.images.length === 0
        text: qsTr("Aucune image trouvée. Placez vos fonds dans Images/Wallpapers, ou choisissez un fichier.")
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    NFileDialog {
        id: fileDialog

        title: qsTr("Choisir un fond d'écran")
        patterns: ["*.png", "*.jpg", "*.jpeg", "*.webp", "*.avif", "*.jxl"]

        onChosenUrls: urls => ThemeManager.wallpaper = urls[0]
    }
}
