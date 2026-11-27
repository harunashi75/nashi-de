import QtQuick
import QtQuick.Controls

Item {
    id: itemRoot

    width: 49
    height: 49

    property string iconName: ""
    property string fallbackText: "❓"
    property string tooltipText: ""

    property bool isRunning: false
    property bool isActive: false
    property int windowCount: 0

    property color accentColor: "#007aff"

    property color borderColor:
        Qt.rgba(1, 1, 1, 0.12)

    signal clicked()

    // ============================================================
    // Icône
    // ============================================================

    Rectangle {
        id: bg

        anchors.fill: parent

        radius: 15

        color: mouseArea.containsMouse
            ? Qt.rgba(0.5, 0.5, 0.5, 0.18)
            : Qt.rgba(0.5, 0.5, 0.5, 0.12)

        border.color: itemRoot.borderColor
        border.width: 1

        // La maquette monte réellement les icônes,
        // plutôt que de seulement les agrandir.
        transform: Translate {
            y: mouseArea.containsMouse ? -8 : 0

            Behavior on y {
                NumberAnimation {
                    duration: 160
                    easing.type: Easing.OutCubic
                }
            }
        }

        scale: mouseArea.containsMouse
            ? 1.08
            : 1.0

        transformOrigin: Item.Bottom

        Behavior on scale {
            NumberAnimation {
                duration: 160
                easing.type: Easing.OutCubic
            }
        }

        Behavior on color {
            ColorAnimation {
                duration: 140
            }
        }

        // ========================================================
        // Vraie icône d'application
        // ========================================================

        Button {
            id: iconBtn

            anchors.centerIn: parent

            width: 34
            height: 34

            icon.name: itemRoot.iconName
            icon.width: 27
            icon.height: 27
            icon.color: "transparent"

            background: null
            enabled: false

            visible:
                itemRoot.iconName !== ""
        }

        // ========================================================
        // Emoji Nova
        // ========================================================

        Text {
            anchors.centerIn: parent

            text: itemRoot.fallbackText

            font.pixelSize: 24

            visible: !iconBtn.visible
        }

        // ========================================================
        // Running / Active
        // ========================================================

        Rectangle {
            id: runningIndicator

            width: itemRoot.isActive
                ? 16
                : 5

            height: 5

            radius: height / 2

            color: itemRoot.accentColor

            anchors.bottom: parent.bottom
            anchors.bottomMargin: -5

            anchors.horizontalCenter:
                parent.horizontalCenter

            visible: itemRoot.isRunning

            Behavior on width {
                NumberAnimation {
                    duration: 120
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

            border.color:
                Qt.rgba(1, 1, 1, 0.30)

            border.width: 1

            Text {
                anchors.centerIn: parent

                text:
                    itemRoot.windowCount > 9
                        ? "9+"
                        : itemRoot.windowCount

                color: "white"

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

    ToolTip.visible:
        mouseArea.containsMouse
        && itemRoot.tooltipText !== ""

    ToolTip.text:
        itemRoot.tooltipText

    ToolTip.delay: 400
}