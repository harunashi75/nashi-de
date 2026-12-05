import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

ColumnLayout {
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

    WallpaperSection {
        Layout.fillWidth: true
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
