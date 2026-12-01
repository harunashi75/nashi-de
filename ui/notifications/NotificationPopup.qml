import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: root

    width: 340
    height: contentLayout.implicitHeight + 28

    radius: 24

    color: root.popupColor

    border.width: 1
    border.color: root.borderColor

    property color popupColor: "#20242C"
    property color borderColor: "#353B46"
    property color textColor: "#F4F4F5"
    property color mutedColor: "#A8ADB7"

    property string appName: ""
    property string summary: ""
    property string body: ""

    property var notificationQueue: []
    property bool notificationActive: false

    visible: opacity > 0

    opacity: 0
    transform: Translate {
        id: popupTranslate
        x: 24
    }

    function showNotification(notification) {
        notificationQueue.push(notification)

        if (!notificationActive)
            showNextNotification()
    }

    // Ferme la bulle et oublie la file (un panneau s'ouvre au même
    // endroit)
    function dismiss() {
        notificationQueue = []
        hideTimer.stop()

        if (opacity > 0)
            hideAnimation.restart()
        else
            notificationActive = false
    }

    function showNextNotification() {
        if (notificationQueue.length === 0) {
            notificationActive = false
            return
        }

        notificationActive = true

        const notification =
            notificationQueue.shift()

        root.appName =
            notification.appName !== undefined
                ? notification.appName
                : ""

        root.summary =
            notification.summary !== undefined
                ? notification.summary
                : ""

        root.body =
            notification.body !== undefined
                ? notification.body
                : ""

        hideAnimation.stop()
        showAnimation.restart()

        hideTimer.interval =
            notificationQueue.length > 0
                ? 2500
                : 5000

        hideTimer.restart()
    }

    Timer {
        id: hideTimer

        interval: 5000
        repeat: false

        onTriggered:
            hideAnimation.restart()
    }

    ParallelAnimation {
        id: showAnimation

        NumberAnimation {
            target: root
            property: "opacity"
            from: 0
            to: 1
            duration: 180 * Theme.motionScale
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: popupTranslate
            property: "x"
            from: 24
            to: 0
            duration: 220 * Theme.motionScale
            easing.type: Easing.OutCubic
        }

        onFinished: {
            notificationActive = false
            showNextNotification()
        }
    }

    ParallelAnimation {
        id: hideAnimation

        NumberAnimation {
            target: root
            property: "opacity"
            from: 1
            to: 0
            duration: 160 * Theme.motionScale
            easing.type: Easing.InCubic
        }

        NumberAnimation {
            target: popupTranslate
            property: "x"
            from: 0
            to: 16
            duration: 180 * Theme.motionScale
            easing.type: Easing.InCubic
        }
    }

    ColumnLayout {
        id: contentLayout

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top

            leftMargin: 16
            rightMargin: 16
            topMargin: 14
        }

        spacing: 4

        Text {
            Layout.fillWidth: true

            text: root.appName

            color: root.mutedColor

            font.pixelSize: 10
            font.bold: true

            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true

            text: root.summary

            color: root.textColor

            font.pixelSize: 13
            font.bold: true

            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true

            visible: root.body.length > 0

            text: root.body

            color: root.mutedColor

            font.pixelSize: 10

            wrapMode: Text.Wrap
        }
    }
}