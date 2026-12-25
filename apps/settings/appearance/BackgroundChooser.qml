pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

import NashiKit

// Le fond du bureau, en Calme : trois petites vues et leur nom, le choisi
// souligné. L'image se choisit en touchant sa vue, et se change par un mot.
Column {
    id: chooser

    readonly property var patterns: ["*.png", "*.jpg", "*.jpeg", "*.webp", "*.avif", "*.jxl", "*.bmp"]
    readonly property bool hasImage: String(ThemeManager.wallpaperUrl) !== ""

    function choose(kind) {
        if (kind === "image" && !hasImage)
            dialog.openFor("open")
        else
            ThemeManager.background = kind
    }

    spacing: 10

    Row {
        spacing: 22

        Repeater {
            model: [
                { value: "sky", label: qsTr("le ciel") },
                { value: "aura", label: qsTr("l’aura") },
                { value: "image", label: qsTr("ton image") }
            ]

            delegate: Item {
                id: option

                required property var modelData
                readonly property string value: modelData.value
                readonly property bool selected: ThemeManager.background === value

                width: 148
                height: view.height + 8 + label.implicitHeight + 6

                activeFocusOnTab: true
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.label
                Accessible.checkable: true
                Accessible.checked: selected
                Accessible.onPressAction: chooser.choose(value)
                Keys.onSpacePressed: chooser.choose(value)
                Keys.onReturnPressed: chooser.choose(value)

                HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: chooser.choose(option.value) }

                Rectangle {
                    id: view

                    width: parent.width
                    height: 84
                    clip: true
                    color: Theme.backgroundColor
                    border.width: 1
                    border.color: option.selected || option.activeFocus ? Theme.textColor
                        : hover.hovered ? Theme.outlineColor : Theme.lineColor

                    Loader {
                        anchors { fill: parent; margins: 1 }
                        active: option.value === "sky"
                        sourceComponent: Rectangle {
                            gradient: Gradient {
                                GradientStop { position: 0; color: Theme.darkMode ? "#111b2c" : "#cadef4" }
                                GradientStop { position: 1; color: Theme.darkMode ? "#2b2a31" : "#f6eadb" }
                            }
                            Rectangle {
                                x: parent.width * 0.66
                                y: 18
                                width: 14
                                height: 14
                                radius: 7
                                color: Theme.darkMode ? "#8f8873" : "#f6cf8a"
                            }
                        }
                    }

                    Loader {
                        anchors { fill: parent; margins: 1 }
                        active: option.value === "aura"
                        sourceComponent: Shape {
                            preferredRendererType: Shape.CurveRenderer

                            ShapePath {
                                strokeWidth: -1
                                fillGradient: RadialGradient {
                                    centerX: 73
                                    centerY: 41
                                    centerRadius: 41
                                    focalX: 73
                                    focalY: 41
                                    GradientStop { position: 0; color: Qt.alpha(Theme.accentColor, 0.35) }
                                    GradientStop { position: 1; color: Qt.alpha(Theme.accentColor, 0) }
                                }
                                PathAngleArc { centerX: 73; centerY: 41; radiusX: 73; radiusY: 41; sweepAngle: 360 }
                            }
                        }
                    }

                    Image {
                        id: picture

                        anchors { fill: parent; margins: 1 }
                        visible: option.value === "image" && chooser.hasImage
                        source: option.value === "image" ? ThemeManager.wallpaperUrl : ""
                        sourceSize: Qt.size(320, 0)
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        autoTransform: true
                    }
                    Text {
                        anchors.centerIn: parent
                        visible: option.value === "image" && picture.status !== Image.Ready
                        text: picture.status === Image.Error ? qsTr("introuvable") : qsTr("choisir…")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                }

                Text {
                    id: label

                    anchors { top: view.bottom; topMargin: 8; horizontalCenter: parent.horizontalCenter }
                    text: option.modelData.label
                    color: option.selected || hover.hovered || option.activeFocus ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(15)
                    Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                }
                Rectangle {
                    anchors { left: label.left; right: label.right; bottom: parent.bottom }
                    height: 1
                    visible: option.selected
                    color: Theme.accentColor
                }
            }
        }
    }

    NButton {
        visible: ThemeManager.background === "image"
        text: qsTr("changer d’image…")
        onClicked: dialog.openFor("open")
    }

    NFileDialog {
        id: dialog

        title: qsTr("Choisir une image")
        patterns: chooser.patterns
        onChosenUrls: urls => {
            ThemeManager.wallpaper = String(urls[0])
            ThemeManager.background = "image"
        }
    }
}
