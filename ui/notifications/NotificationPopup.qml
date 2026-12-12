import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: root

    // Pastille de la maquette Nashi Vision : une ligne, qui descend du haut
    property bool pill: false
    property int maximumWidth: 640
    property int urgency: 1

    width: pill ? Math.min(maximumWidth, pillRow.implicitWidth + 36) : 340
    height: pill ? 44 : contentLayout.implicitHeight + 28

    radius: pill ? 22 : 24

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
    // Pour ses boutons (NotificationActions) et le clic sur la bulle
    property int notificationId: 0
    property var actions: []
    readonly property bool hasDefault: actions ? actions.indexOf("default") % 2 === 0 : false

    // Le clic sur la bulle : l'action « default » de l'application
    function activate() {
        if (hasDefault)
            NotificationManager.invokeAction(notificationId, "default")
        leave()
    }

    // La bulle a servi : elle s'en va
    function leave() {
        hideTimer.stop()
        hideAnimation.restart()
    }

    property var notificationQueue: []
    property bool notificationActive: false

    visible: opacity > 0

    opacity: 0
    transform: Translate {
        id: popupTranslate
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

        root.urgency =
            notification.urgency !== undefined
                ? notification.urgency
                : 1

        root.notificationId = notification.id !== undefined ? notification.id : 0
        root.actions = notification.actions !== undefined ? notification.actions : []

        hideAnimation.stop()
        showAnimation.restart()

        // Avec des boutons : le temps de les lire
        hideTimer.interval =
            notificationQueue.length > 0
                ? 2500
                : actionButtons.visible || pillActions.visible ? 8000
                : root.pill ? 4000 : 5000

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
            property: root.pill ? "y" : "x"
            from: root.pill ? -64 : 24
            to: 0
            duration: (root.pill ? 450 : 220) * Theme.motionScale
            easing.type: Easing.OutCubic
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
            property: root.pill ? "y" : "x"
            from: 0
            to: root.pill ? -64 : 16
            duration: (root.pill ? 300 : 180) * Theme.motionScale
            easing.type: Easing.InCubic
        }

        // La suivante attend que la précédente soit partie
        onFinished: showNextNotification()
    }

    // Sous le pointeur, elle reste ; un clic la déclenche (action « default »)
    HoverHandler {
        id: hover

        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onHoveredChanged: {
            if (hovered)
                hideTimer.stop()
            else if (root.notificationActive && root.opacity > 0)
                hideTimer.restart()
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: root.hasDefault ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.activate()
    }

    Row {
        id: pillRow

        visible: root.pill
        anchors.verticalCenter: parent.verticalCenter
        x: 18
        spacing: 10

        // La largeur laissée au texte, une fois le point, les boutons et les
        // marges ôtés
        readonly property int room: root.maximumWidth - 54
            - (pillActions.visible ? pillActions.width + 10 : 0)

        // Le point lumineux de la maquette (halo de 12 px)
        Item {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8

            RectangularShadow {
                anchors.fill: dot
                radius: dot.radius
                blur: 12
                color: dot.color
            }
            Rectangle {
                id: dot

                anchors.fill: parent
                radius: 4
                color: root.urgency === 2 ? Theme.dangerColor : Theme.accentColor
            }
        }
        Text {
            id: pillTitle

            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, pillRow.room)
            textFormat: Text.PlainText
            elide: Text.ElideRight
            maximumLineCount: 1
            text: (root.summary !== "" ? root.summary : root.appName).replace(/\s+/g, " ")
            color: root.textColor
            font { family: "Ubuntu"; pixelSize: 15 }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: text !== "" && width > 40
            width: Math.max(0, Math.min(implicitWidth, pillRow.room - pillTitle.width - 10))
            textFormat: Text.PlainText
            elide: Text.ElideRight
            maximumLineCount: 1
            text: root.body.replace(/\s+/g, " ")
            color: root.mutedColor
            font { family: "Ubuntu"; pixelSize: 15 }
        }
        NotificationActions {
            id: pillActions

            anchors.verticalCenter: parent.verticalCenter
            notificationId: root.notificationId
            actions: root.actions
            textColor: root.textColor
            onInvoked: root.leave()
        }
    }

    ColumnLayout {
        id: contentLayout

        visible: !root.pill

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

        NotificationActions {
            id: actionButtons

            Layout.topMargin: 6
            Layout.bottomMargin: 2
            notificationId: root.notificationId
            actions: root.actions
            textColor: root.textColor
            onInvoked: root.leave()
        }
    }
}