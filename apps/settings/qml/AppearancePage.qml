import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

ColumnLayout {
    id: page

    // Ouvre une autre page de Réglages (Fond d'écran → plus de choix)
    signal pageRequested(string page)

    spacing: 10

    PageHeader {
        title: "Apparence"
        subtitle: "Personnalisez votre espace de travail."
    }

    SectionLabel { text: "Mode" }

    SettingsGroup {
        padding: 15

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    { value: "auto", label: "Automatique" },
                    { value: "light", label: "Clair" },
                    { value: "dark", label: "Sombre" }
                ]

                delegate: Button {
                    id: modeButton

                    required property var modelData
                    readonly property bool selected: ThemeManager.mode === modelData.value
                    readonly property bool previewDark: modelData.value === "dark"
                        || (modelData.value === "auto" && Theme.darkMode)

                    Layout.fillWidth: true
                    Layout.preferredWidth: 150
                    text: modelData.label
                    Accessible.checkable: true
                    Accessible.checked: selected
                    padding: 8

                    onClicked: ThemeManager.mode = modelData.value

                    background: Rectangle {
                        radius: 18
                        color: modeButton.hovered ? Theme.surfaceHoverColor : Theme.panelColor
                        border.width: modeButton.selected || modeButton.visualFocus ? 2 : 0
                        border.color: Theme.accentColor
                    }

                    contentItem: ColumnLayout {
                        spacing: 8

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 65
                            radius: 12
                            color: modeButton.previewDark ? "#20212b" : "#eae8f4"

                            Column {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 6

                                Rectangle {
                                    width: parent.width * 0.75
                                    height: 8
                                    radius: 4
                                    color: Theme.accentColor
                                }

                                Rectangle {
                                    width: parent.width
                                    height: 32
                                    radius: 10
                                    color: modeButton.previewDark ? "#393b4b" : "#ffffff"
                                }
                            }
                        }

                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            text: modeButton.text
                            color: Theme.textColor
                            font.pixelSize: 13
                        }
                    }
                }
            }
        }
    }

    SectionLabel { text: "Couleur d’accent" }

    SettingsGroup {
        padding: 15

        Row {
            spacing: 8

            Repeater {
                model: ThemeManager.palettes()

                delegate: Button {
                    id: swatch

                    required property string modelData
                    readonly property bool selected: ThemeManager.palette === modelData
                    implicitWidth: 35
                    implicitHeight: 35
                    text: Theme.accentNames[modelData]
                    Accessible.checkable: true
                    Accessible.checked: selected
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    ToolTip.text: text

                    contentItem: Item {}
                    background: Rectangle {
                        radius: width / 2
                        color: Theme.accents[swatch.modelData]
                        border.width: swatch.selected || swatch.visualFocus ? 2 : 0
                        border.color: Theme.textColor
                    }

                    onClicked: ThemeManager.palette = modelData
                }
            }
        }
    }

    // ============================================================
    // Fond d'écran : fond Nashi, puis les dégradés de la maquette
    // ============================================================

    SectionLabel { text: "Fond d’écran" }

    SettingsGroup {
        padding: 15
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Repeater {
                model: [
                    { value: "", label: "Nashi" },
                    { value: "gradient:#235b62", label: "Océan" },
                    { value: "gradient:#784b58", label: "Crépuscule" },
                    { value: "gradient:#426953", label: "Forêt" }
                ]

                delegate: Rectangle {
                    id: preset

                    required property var modelData

                    readonly property bool selected:
                        ThemeManager.wallpaper === modelData.value

                    Layout.fillWidth: true
                    Layout.preferredHeight: 65

                    radius: 12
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
                    // coins.
                    Rectangle {
                        readonly property int band: 6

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
