pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Effects
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Fond d'écran : Nashi Flow (animé), fond fixe, couleur unie, ou
// image. Appliqué tout de suite au bureau.
ColumnLayout {
    id: page

    spacing: 10

    readonly property string current: ThemeManager.wallpaper

    // Couleurs assorties au fond Nashi (maquette : prune, sarcelle,
    // vieux rose), puis des tons plus sombres et plus clairs
    readonly property var colors: [
        "#514269", "#244b57", "#784b58", "#202b50",
        "#151727", "#2c2e3b", "#eae8f4", "#f9f8ff"
    ]

    readonly property int tileWidth: 196
    readonly property int tileHeight: 118

    PageHeader {
        title: "Fond d'écran"
        subtitle: "Le fond du bureau change dès que vous cliquez."
    }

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
    // Fonds prédéfinis et couleurs
    // ============================================================

    SectionLabel {
        text: "Nashi Flow (animé)"
    }

    // Aperçus fixes : les teintes de ui/wallpaper/nashi-flow.html
    Flow {
        Layout.fillWidth: true
        spacing: 14

        Repeater {
            model: [
                { value: "", label: "Selon le thème", light: !Theme.darkMode },
                { value: "flow:dark", label: "Sombre", light: false },
                { value: "flow:light", label: "Clair", light: true }
            ]

            delegate: Tile {
                id: flow

                required property var modelData

                label: modelData.label
                selected: page.current === modelData.value
                onPicked: ThemeManager.wallpaper = modelData.value

                Rectangle {
                    anchors.fill: parent

                    gradient: Gradient {
                        GradientStop { position: 0; color: flow.modelData.light ? "#f9f8ff" : "#151326" }
                        GradientStop { position: 0.35; color: flow.modelData.light ? "#c5b5f5" : "#514080" }
                        GradientStop { position: 0.65; color: flow.modelData.light ? "#e8e0fa" : "#8069b7" }
                        GradientStop { position: 1; color: flow.modelData.light ? "#b7a8ff" : "#281d45" }
                    }
                }
            }
        }
    }

    SectionLabel {
        text: "Fonds prédéfinis"
    }

    Flow {
        Layout.fillWidth: true
        spacing: 14

        Repeater {
            model: [
                { color: "transparent", label: "Fond Nashi fixe" },
                { color: "#235b62", label: "Océan" },
                { color: "#784b58", label: "Crépuscule" },
                { color: "#426953", label: "Forêt" }
            ]

            delegate: Tile {
                id: preset

                required property var modelData
                readonly property string value: modelData.color === "transparent" ? "nashi" : "gradient:" + modelData.color

                label: modelData.label
                selected: page.current === value
                onPicked: ThemeManager.wallpaper = value

                NWallpaper {
                    anchors.fill: parent
                    presetColor: preset.modelData.color
                }
            }
        }
    }

    SectionLabel {
        text: "Couleurs"
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Repeater {
            model: page.colors

            delegate: Rectangle {
                id: swatch

                required property string modelData

                readonly property bool selected: page.current === "color:" + modelData

                width: 52
                height: 52
                radius: 18

                color: modelData

                border.width: selected ? 3 : 1
                border.color: selected ? Theme.accentColor : Theme.hairlineColor

                Text {
                    anchors.centerIn: parent

                    visible: swatch.selected
                    text: "✓"
                    color: Qt.color(swatch.modelData).hslLightness > 0.5 ? "#25243a" : "white"
                    font.pixelSize: 16
                    font.weight: Font.Bold
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor

                    onClicked: ThemeManager.wallpaper = "color:" + swatch.modelData
                }
            }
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

            text: "Images"
        }

        NButton {
            text: "Choisir une image…"
            iconName: "document-open-symbolic"
            onClicked: fileDialog.open()
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 14

        // Image choisie hors de la bibliothèque : affichée en premier
        Tile {
            readonly property bool custom: page.current !== ""
                && page.current !== "nashi"
                && !page.current.startsWith("flow:")
                && !page.current.startsWith("color:")
                && !page.current.startsWith("gradient:")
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
        text: "Aucune image trouvée. Placez vos fonds dans Images/Wallpapers, "
            + "ou choisissez un fichier."
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    FileDialog {
        id: fileDialog

        title: "Choisir un fond d'écran"
        nameFilters: [ "Images (*.png *.jpg *.jpeg *.webp *.avif *.jxl)" ]

        onAccepted: ThemeManager.wallpaper = selectedFile
    }
}
