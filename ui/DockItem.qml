import QtQuick
import QtQuick.Controls

Item {
    id: itemRoot

    width: 52
    height: 52

    property string iconName: ""
    property string fallbackText: "❓"

    // Icône symbolique du thème (monochrome, teintée), pour les
    // boutons propres à Nashi (lanceur, réglages, quitter).
    property string symbolIcon: ""

    // Tuile de marque Nashi (dégradé + pastille), pour le lanceur.
    property bool brand: false
    readonly property var nashiRoot: Window.window
    readonly property bool dark:
        nashiRoot && nashiRoot.darkMode === true

    property color symbolTint:
        nashiRoot && nashiRoot.mutedTextColor !== undefined
            ? nashiRoot.mutedTextColor
            : "#705e76"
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

        radius: 18

        // Pastille claire et douce (ni gris, ni sombre)
        color: mouseArea.containsMouse
            ? Qt.rgba(1, 1, 1, itemRoot.dark ? 0.16 : 0.78)
            : Qt.rgba(1, 1, 1, itemRoot.dark ? 0.08 : 0.50)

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
        // Emoji Nashi
        // ========================================================

        Rectangle {
            anchors.centerIn: parent

            width: 33
            height: 33
            radius: 12

            visible: itemRoot.brand

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0
                    color: itemRoot.nashiRoot
                           && itemRoot.nashiRoot.accentSecondaryColor !== undefined
                        ? itemRoot.nashiRoot.accentSecondaryColor
                        : "#f6b9d1"
                }

                GradientStop {
                    position: 1
                    color: itemRoot.accentColor
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: 11
                height: 11
                radius: 5.5
                color: Qt.rgba(1, 1, 1, 0.92)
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

    ToolTip {
        id: tip

        visible: mouseArea.containsMouse
                 && itemRoot.tooltipText !== ""
        delay: 350
        text: itemRoot.tooltipText

        // Au-dessus de l'icône (qui monte au survol)
        y: -height - 14
        x: (itemRoot.width - width) / 2

        padding: 9
        leftPadding: 14
        rightPadding: 14

        contentItem: Text {
            text: tip.text
            font.pixelSize: 12
            font.weight: Font.Medium
            color: itemRoot.nashiRoot
                   && itemRoot.nashiRoot.textColor !== undefined
                ? itemRoot.nashiRoot.textColor
                : "#33253c"
        }

        background: Rectangle {
            radius: height / 2
            color: itemRoot.nashiRoot
                   && itemRoot.nashiRoot.strongGlassColor !== undefined
                ? itemRoot.nashiRoot.strongGlassColor
                : Qt.rgba(1, 1, 1, 0.95)
            border.width: 1
            border.color: itemRoot.borderColor
        }
    }
}
