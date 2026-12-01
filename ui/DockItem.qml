import QtQuick
import QtQuick.Controls
import NashiUI
import NashiKit

Item {
    id: itemRoot

    width: Theme.dockButtonSize
    height: Theme.dockButtonSize

    property string iconName: ""
    property url iconSource: ""
    property string fallbackText: "❓"

    // Icône symbolique du thème (monochrome, teintée), pour les
    // boutons propres à Nashi (lanceur, réglages, quitter).
    property string symbolIcon: ""

    // Bouton du lanceur : le « ◉ » de la maquette, à l'accent.
    property bool brand: false
    readonly property bool dark:
        Theme.darkMode

    property color symbolTint:
        Theme.mutedTextColor
    property string tooltipText: ""

    property bool isRunning: false
    property bool isActive: false
    property int windowCount: 0

    property color accentColor: "#007aff"

    property color borderColor: Theme.borderColor

    signal clicked()

    // ============================================================
    // Icône
    // ============================================================

    Rectangle {
        id: bg

        anchors.fill: parent

        radius: Theme.dockButtonRadius

        color: mouseArea.containsMouse
            ? Theme.surfaceHoverColor
            : Theme.surfaceColor

        scale: mouseArea.pressed ? 0.94 : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 120 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }

        Behavior on color {
            ColorAnimation {
                duration: 140 * Theme.motionScale
            }
        }

        // ========================================================
        // Vraie icône d'application
        // ========================================================

        Button {
            id: iconBtn

            anchors.centerIn: parent

            width: 32
            height: 32

            icon.name: itemRoot.iconName
            icon.source: itemRoot.iconSource
            icon.width: 26
            icon.height: 26
            icon.color: "transparent"

            background: null
            enabled: false

            visible: itemRoot.iconName !== "" || itemRoot.iconSource.toString() !== ""
        }

        // ========================================================
        // Emoji Nashi
        // ========================================================

        Rectangle {
            anchors.centerIn: parent

            width: 22
            height: 22
            radius: 11

            visible: itemRoot.brand

            color: "transparent"
            border.color: Theme.accentColor
            border.width: 2.5

            Rectangle {
                anchors.centerIn: parent
                width: 10
                height: 10
                radius: 5
                color: Theme.accentColor
            }
        }

        NIcon {
            anchors.centerIn: parent

            name: itemRoot.symbolIcon
            tint: itemRoot.symbolTint
            size: 24

            visible: itemRoot.symbolIcon !== ""
        }

        Text {
            anchors.centerIn: parent

            text: itemRoot.fallbackText

            font.pixelSize: 24

            visible: !iconBtn.visible
                     && itemRoot.symbolIcon === ""
                     && !itemRoot.brand
        }

        // ========================================================
        // Running / Active
        // ========================================================

        Rectangle {
            id: runningIndicator

            width: itemRoot.isActive
                ? 14
                : 6

            height: 4

            radius: height / 2

            color: itemRoot.accentColor

            anchors.bottom: parent.bottom
            anchors.bottomMargin: 3

            anchors.horizontalCenter:
                parent.horizontalCenter

            visible: itemRoot.isRunning

            Behavior on width {
                NumberAnimation {
                    duration: 120 * Theme.motionScale
                    easing.type: Easing.OutCubic
                }
            }
        }

        // ========================================================
        // Nombre de fenêtres
        // ========================================================

        Rectangle {
            id: windowBadge

            width: 18
            height: 18

            radius: 9

            anchors.top: parent.top
            anchors.right: parent.right

            anchors.topMargin: -3
            anchors.rightMargin: -3

            visible:
                itemRoot.windowCount > 1

            color: itemRoot.accentColor

            border.color: Theme.basePanelColor

            border.width: 1

            Text {
                anchors.centerIn: parent

                text:
                    itemRoot.windowCount > 9
                        ? "9+"
                        : itemRoot.windowCount

                color: Theme.inkColor

                font.pixelSize:
                    itemRoot.windowCount > 9
                        ? 8
                        : 10

                font.bold: true
            }
        }
    }

    // ============================================================
    // Interaction
    // ============================================================

    MouseArea {
        id: mouseArea

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: {
            itemRoot.clicked()
        }
    }

    ToolTip {
        id: tip

        visible: mouseArea.containsMouse
                 && itemRoot.tooltipText !== ""
        delay: 350
        text: itemRoot.tooltipText

        // Au-dessus de l'icône
        y: -height - 18
        x: (itemRoot.width - width) / 2

        padding: 9
        leftPadding: 14
        rightPadding: 14

        contentItem: Text {
            text: tip.text
            font.pixelSize: 12
            font.weight: Font.Medium
            color: Theme.textColor
        }

        background: Rectangle {
            radius: height / 2
            color: Theme.strongGlassColor
            border.width: 1
            border.color: Theme.borderColor
        }
    }
}
