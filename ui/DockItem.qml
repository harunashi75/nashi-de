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
    property bool isMinimized: false
    property int windowCount: 0

    property color accentColor: "#007aff"

    property color borderColor: Theme.borderColor

    signal clicked()
    signal contextRequested()

    // Glisser pour réordonner : écart depuis le point d'appui, dans la scène
    property bool movable: false
    readonly property bool dragging: mouseArea.dragging
    signal dragMoved(point offset)
    signal dragFinished(bool accepted)

    Accessible.role: Accessible.Button
    Accessible.name: tooltipText
    Accessible.onPressAction: clicked()

    // ============================================================
    // Icône
    // ============================================================

    Rectangle {
        id: bg

        anchors.left: parent.left
        anchors.right: parent.right
        height: parent.height

        radius: Theme.dockButtonRadius

        color: itemRoot.brand ? itemRoot.accentColor
            : mouseArea.containsMouse ? Theme.surfaceHoverColor
            : itemRoot.isActive ? Qt.tint(Theme.surfaceColor, Theme.withAlpha(itemRoot.accentColor, 0.22))
            : Theme.surfaceColor

        y: mouseArea.containsMouse && !itemRoot.dragging && !Theme.reduceMotion ? -2 : 0

        Behavior on y {
            NumberAnimation { duration: Theme.motionFast }
        }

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

        NIcon {
            id: iconBtn

            anchors.centerIn: parent

            name: itemRoot.iconName
            source: itemRoot.iconSource
            // Les applications gardent leur icône en couleurs
            size: glyph !== "" ? 26 : 32
            horizontalPadding: 0
            tint: glyph !== "" ? Theme.textColor : "transparent"
            enabled: false

            visible: itemRoot.iconName !== "" || itemRoot.iconSource.toString() !== ""
        }

        NIcon {
            anchors.centerIn: parent
            visible: itemRoot.brand
            source: "qrc:/qt/qml/NashiKit/icons/shell-launcher.svg"
            tint: Theme.inkColor
            size: 25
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
            opacity: itemRoot.isMinimized ? 0.45 : 1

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

        acceptedButtons: Qt.LeftButton | Qt.RightButton

        // Après un clic, l'info-bulle ne revient qu'au prochain survol
        property bool dismissed: false

        onExited: dismissed = false

        property bool dragging: false
        property bool dragged: false
        property point origin

        // Sinon le défilement du dock reprend le geste
        preventStealing: itemRoot.movable

        onPressed: function(event) {
            dragged = false
            origin = mapToItem(null, event.x, event.y)
        }

        onPositionChanged: function(event) {
            if (!itemRoot.movable || !(pressedButtons & Qt.LeftButton))
                return

            const point = mapToItem(null, event.x, event.y)
            const offset = Qt.point(point.x - origin.x, point.y - origin.y)
            if (!dragging && Math.hypot(offset.x, offset.y) < Qt.styleHints.startDragDistance)
                return

            dragging = dragged = dismissed = true
            itemRoot.dragMoved(offset)
        }

        onReleased: {
            if (dragging) {
                dragging = false
                itemRoot.dragFinished(true)
            }
        }

        onCanceled: {
            if (dragging) {
                dragging = false
                itemRoot.dragFinished(false)
            }
        }

        onClicked: function(event) {
            if (dragged)
                return

            dismissed = true

            if (event.button === Qt.RightButton)
                itemRoot.contextRequested()
            else
                itemRoot.clicked()
        }
    }

    ToolTip {
        id: tip

        visible: mouseArea.containsMouse
                 && !mouseArea.dismissed
                 && itemRoot.tooltipText !== ""
        delay: 350
        text: itemRoot.tooltipText

        // Du côté opposé au bord de l'écran qui porte le dock
        x: ThemeManager.dockPosition === "left" ? itemRoot.width + 18
            : ThemeManager.dockPosition === "right" ? -width - 18
            : (itemRoot.width - width) / 2
        y: ThemeManager.dockPosition === "bottom" ? -height - 18
            : (itemRoot.height - height) / 2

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
            radius: Theme.radiusMenuItem
            color: Theme.surfaceHoverColor
            border.width: 1
            border.color: Theme.borderColor
        }
    }
}
