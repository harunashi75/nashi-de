import QtQuick
import QtQuick.Layouts

import NashiUI
import NashiKit

Rectangle {
    id: island

    // ========================================================
    // Nashi Design Language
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
    property bool dark: false

    property int notificationCount: 0
    property int unreadNotificationCount: 0

    signal notificationsRequested()

    // ========================================================
    // Geometry — NDL 1.0
    // ========================================================

    readonly property int collapsedWidth: 232
    readonly property int collapsedHeight: 44

    readonly property int expandedWidth: 365
    readonly property int expandedHeight: 78

    width: expanded ? expandedWidth : collapsedWidth
    height: expanded ? expandedHeight : collapsedHeight

    radius: expanded ? 32 : height / 2

    // Prune très sombre (pas de noir pur) + liseré de lumière
    color: dark
        ? (expanded ? "#3a2a46" : "#42304f")
        : (expanded ? "#241a2d" : "#2b2033")

    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.08)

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
        // Nashi badge
        // ----------------------------------------------------

        Rectangle {
            Layout.preferredWidth: 26
            Layout.preferredHeight: 26

            radius: 13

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

            Rectangle {
                anchors.centerIn: parent

                width: 8
                height: 8
                radius: 4

                color: Qt.rgba(1, 1, 1, 0.92)
            }
        }

        // ----------------------------------------------------
        // Context
        // ----------------------------------------------------

        Text {
            Layout.fillWidth: true

            text:
                island.unreadNotificationCount > 0
                    ? island.unreadNotificationCount
                        + (island.unreadNotificationCount === 1
                           ? " notification"
                           : " notifications")
                    : "Tout est calme"

            color: "#fbf3fd"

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

            color: Qt.rgba(1, 1, 1, 0.62)

            font.pixelSize: 12
            font.weight: Font.Medium
        }

        // ----------------------------------------------------
        // Expanded actions
        // ----------------------------------------------------

        Row {
            visible: island.expanded

            spacing: 7

            // Media placeholder from the official mockup.
            // It stays disabled until Nashi has a real media backend.

            Rectangle {
                width: 28
                height: 28

                radius: 14

                color: Qt.rgba(1, 1, 1, 0.09)

                opacity: 0.45

                NIcon {
                    anchors.centerIn: parent

                    name: "media-playback-start-symbolic"
                    tint: "#ffffff"
                    size: 14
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

                NIcon {
                    anchors.centerIn: parent

                    name: "notifications-symbolic"
                    tint: "#ffffff"
                    size: 15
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