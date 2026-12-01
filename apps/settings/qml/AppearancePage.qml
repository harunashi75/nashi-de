import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

// Apparence (maquette Nashi DE 1.1 : settings('Apparence')) :
//   - groupe 1 : Thème, Couleur d'accent
//   - groupe 2 : Fond d'écran (préréglages)
// En plus de la maquette : les couleurs Nashi des apps KDE.
// Tout s'applique aussitôt au shell (ThemeManager partage son état).
ColumnLayout {
    id: page

    // Ouvre une autre page de Réglages (Fond d'écran → plus de choix)
    signal pageRequested(string page)

    spacing: 10

    PageHeader {
        title: "Apparence"
        subtitle: "Personnalisez votre espace de travail."
    }

    // ============================================================
    // Thème et couleur d'accent
    // ============================================================

    NCard {
        Layout.fillWidth: true

        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: -2
            Layout.bottomMargin: 10

            Text {
                Layout.fillWidth: true

                text: "Thème"
                color: Theme.textColor
                font.pixelSize: 14
                font.weight: Font.Bold
            }

            NSegmented {
                Layout.preferredWidth: 270
                implicitHeight: 38

                options: [
                    { value: "auto", text: "Auto" },
                    { value: "light", text: "Clair" },
                    { value: "dark", text: "Sombre" }
                ]

                current: ThemeManager.mode
                onActivated: (value) => ThemeManager.mode = value
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: -2

            Text {
                Layout.fillWidth: true

                text: "Couleur d'accent"
                color: Theme.textColor
                font.pixelSize: 14
                font.weight: Font.Bold
            }

            Row {
                spacing: 4

                Repeater {
                    model: ThemeManager.palettes()

                    delegate: Rectangle {
                        id: swatch

                        required property string modelData

                        readonly property bool selected:
                            ThemeManager.palette === modelData

                        width: 34
                        height: 34
                        radius: 17

                        color: Theme.accents[modelData]

                        border.width: 2
                        border.color: selected
                            ? Theme.textColor
                            : Qt.rgba(1, 1, 1, 0.33)

                        Text {
                            anchors.centerIn: parent

                            visible: swatch.selected
                            text: "✓"
                            color: Theme.inkColor
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }

                        ToolTip.visible: swatchMouse.containsMouse
                        ToolTip.delay: 400
                        ToolTip.text: Theme.accentNames[modelData]

                        MouseArea {
                            id: swatchMouse

                            anchors.fill: parent

                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor

                            onClicked: ThemeManager.palette = swatch.modelData
                        }
                    }
                }
            }
        }
    }

    // ============================================================
    // Fond d'écran : fond Nashi, puis les dégradés de la maquette
    // ============================================================

    NCard {
        Layout.fillWidth: true

        spacing: 10

        Text {
            text: "Fond d'écran"
            color: Theme.textColor
            font.pixelSize: 14
            font.weight: Font.Bold
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Repeater {
                model: [
                    { value: "", label: "Nashi" },
                    { value: "gradient:#514269", label: "Prune" },
                    { value: "gradient:#244b57", label: "Sarcelle" },
                    { value: "gradient:#784b58", label: "Vieux rose" }
                ]

                delegate: Rectangle {
                    id: preset

                    required property var modelData

                    readonly property bool selected:
                        ThemeManager.wallpaper === modelData.value

                    Layout.fillWidth: true
                    Layout.preferredHeight: 65

                    radius: Theme.radiusPill
                    color: "transparent"

                    // Aperçu : le vrai fond, en miniature, aux coins
                    // arrondis par le masque de la carte
                    Rectangle {
                        id: mask

                        anchors.fill: parent
                        radius: parent.radius
                        clip: true
                        color: "transparent"

                        NWallpaper {
                            anchors.fill: parent

                            presetColor: preset.modelData.value === ""
                                ? "transparent"
                                : preset.modelData.value.substring(9)
                        }
                    }

                    // Coins arrondis : clip ne suit pas le rayon, alors
                    // un cadre de la couleur du groupe recouvre les
                    // coins. Son bord intérieur a le rayon de l'aperçu ;
                    // son épaisseur doit dépasser rayon × (√2 − 1)
                    // (24 → 10) sans atteindre l'aperçu voisin.
                    Rectangle {
                        readonly property int band: 11

                        anchors.fill: parent
                        anchors.margins: -band

                        radius: preset.radius + band
                        color: "transparent"

                        border.width: band
                        border.color: Theme.cardColor
                    }

                    Rectangle {
                        anchors.fill: parent

                        radius: parent.radius
                        color: "transparent"

                        border.width: preset.selected ? 3 : 0
                        border.color: Theme.accentColor
                    }

                    Text {
                        anchors.left: parent.left
                        anchors.bottom: parent.bottom
                        anchors.margins: 10
                        anchors.leftMargin: 14

                        text: preset.modelData.label
                        color: "white"
                        style: Text.Raised
                        styleColor: Qt.rgba(0, 0, 0, 0.3)
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor

                        onClicked: ThemeManager.wallpaper = preset.modelData.value
                    }
                }
            }
        }

        // Plus de choix (couleurs, images) : page Fond d'écran
        NButton {
            text: "Couleurs et images…"
            onClicked: page.pageRequested("wallpaper")
        }
    }

    // ============================================================
    // Hors maquette : apps KDE
    // ============================================================

    SettingRow {
        title: "Couleurs Nashi dans les apps KDE"
        description: "Dolphin, Konsole, Kate… prennent le schéma NashiLight "
            + "ou NashiDark à chaque changement de thème ; ce bouton le "
            + "réapplique."

        NButton {
            text: "Réappliquer"
            onClicked: ThemeManager.applyNashiThemeToApps()
        }
    }
}
