import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

// Mode clair, sombre ou automatique (Apparence, assistant d'accueil)
RowLayout {
    spacing: 8

    Repeater {
        model: [
            { value: "light", label: qsTr("Clair") },
            { value: "dark", label: qsTr("Sombre") },
            { value: "auto", label: qsTr("Automatique") }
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
