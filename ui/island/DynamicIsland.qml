import QtQuick
import QtQuick.Layouts

Rectangle {
    id: island

    // ========================================================
    // Nova Design Language
    // ========================================================

    property color accentColor: "#ff85a1"
    property color accentSecondaryColor: "#ffd166"
    property color mutedColor: "#a0aab8"

    property int motionFast: 160
    property int motionNormal: 260
    property int motionSlow: 420

    // ========================================================
    // State
    // ========================================================

    property bool expanded: false

    property int notificationCount: 0
    property int unreadNotificationCount: 0

    signal notificationsRequested()

    // ========================================================
    // Geometry — NDL 1.0
    // ========================================================

    readonly property int collapsedWidth: 196
    readonly property int collapsedHeight: 44

    readonly property int expandedWidth: 365
    readonly property int expandedHeight: 78

    width: expanded ? expandedWidth : collapsedWidth
    height: expanded ? expandedHeight : collapsedHeight

    radius: expanded ? 29 : 23

    color: expanded ? "#0a0c10" : "#000000"

    border.width: 0

    // ========================================================
    // Motion
    // ========================================================

    Behavior on width {
        NumberAnimation {
            duration: island.motionNormal
            easing.type: Easing.OutCubic
        }
    }

    Behavior on height {
        NumberAnimation {
            duration: island.motionNormal
            easing.type: Easing.OutCubic
        }
    }

    Behavior on radius {
        NumberAnimation {
            duration: island.motionNormal
            easing.type: Easing.OutCubic
        }
    }

    Behavior on color {
        ColorAnimation {
            duration: island.motionNormal
        }
    }

    // ========================================================
    // Main content
    // ========================================================

    RowLayout {
        anchors {
            fill: parent

            leftMargin: island.expanded ? 20 : 15
            rightMargin: island.expanded ? 20 : 15
            topMargin: island.expanded ? 12 : 0
            bottomMargin: island.expanded ? 12 : 0
        }

        spacing: 10

        // ----------------------------------------------------
        // Nova badge
        // ----------------------------------------------------

        Rectangle {
            Layout.preferredWidth: 27
            Layout.preferredHeight: 27

            radius: 13.5

            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop {
                    position: 0.0
                    color: island.accentColor
                }

                GradientStop {
                    position: 1.0
                    color: island.accentSecondaryColor
                }
            }

            Text {
                anchors.centerIn: parent

                text: "✨"

                color: "#ffffff"

                font.pixelSize: 14
            }
        }

        // ----------------------------------------------------
        // Context
        // ----------------------------------------------------

        Text {
            Layout.fillWidth: true

            text:
                island.unreadNotificationCount > 0
                    ? "✨ Nova · "
                        + island.unreadNotificationCount
                        + (island.unreadNotificationCount === 1
                           ? " notification"
                           : " notifications")
                    : "✨ Nova · Tout est calme"

            color: "#ffffff"

            font.pixelSize: 13
            font.weight: Font.DemiBold

            elide: Text.ElideRight
        }

        // ----------------------------------------------------
        // Clock — compact only
        // ----------------------------------------------------

        Text {
            id: islandClock

            visible: !island.expanded

            text: Qt.formatTime(new Date(), "hh:mm")

            color: Qt.rgba(1, 1, 1, 0.70)

            font.pixelSize: 12
        }

        // ----------------------------------------------------
        // Expanded actions
        // ----------------------------------------------------

        Row {
            visible: island.expanded

            spacing: 7

            // Media placeholder from the official mockup.
            // It stays disabled until Nova has a real media backend.

            Rectangle {
                width: 28
                height: 28

                radius: 14

                color: Qt.rgba(1, 1, 1, 0.09)

                opacity: 0.45

                Text {
                    anchors.centerIn: parent

                    text: "▶"

                    color: "#ffffff"

                    font.pixelSize: 11
                }
            }

            Rectangle {
                id: notificationButton

                width: 28
                height: 28

                radius: 14

                color:
                    notificationMouse.containsMouse
                        ? Qt.rgba(1, 1, 1, 0.18)
                        : Qt.rgba(1, 1, 1, 0.09)

                Behavior on color {
                    ColorAnimation {
                        duration: island.motionFast
                    }
                }

                Text {
                    anchors.centerIn: parent

                    text: "🔔"

                    color: "#ffffff"

                    font.pixelSize: 12
                }

                MouseArea {
                    id: notificationMouse

                    anchors.fill: parent

                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: {
                        island.notificationsRequested()
                        island.expanded = false
                    }
                }
            }
        }
    }

    // ========================================================
    // Compact interaction
    // ========================================================

    MouseArea {
        id: compactMouse

        anchors.fill: parent

        enabled: !island.expanded
        visible: !island.expanded

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked:
            island.expanded = true
    }

    // ========================================================
    // Expanded background interaction
    //
    // Behind the action buttons so 🔔 keeps its own click.
    // ========================================================

    MouseArea {
        id: expandedBackgroundMouse

        anchors.fill: parent

        enabled: island.expanded
        visible: island.expanded

        z: -1

        cursorShape: Qt.PointingHandCursor

        onClicked:
            island.expanded = false
    }

    // ========================================================
    // Clock
    // ========================================================

    Timer {
        interval: 1000
        running: true
        repeat: true

        onTriggered:
            islandClock.text =
                Qt.formatTime(new Date(), "hh:mm")
    }
}