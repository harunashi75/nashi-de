import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiUI

Rectangle {
    id: button

    required property var trayItem
    property bool showLabel: false
    signal selected()

    implicitWidth: showLabel ? content.implicitWidth + 18 : 34
    implicitHeight: 34
    radius: showLabel ? 10 : height / 2
    color: pointer.containsMouse || activeFocus ? Theme.surfaceHoverColor : "transparent"
    activeFocusOnTab: showLabel

    Accessible.role: Accessible.Button
    Accessible.name: trayItem.title
    Accessible.onPressAction: trigger(Qt.LeftButton)

    function trigger(mouseButton, x = width / 2, y = height / 2) {
        const position = mapToGlobal(x, y)
        if (mouseButton === Qt.RightButton) {
            TrayService.openMenu(trayItem.id, position)
        } else if (mouseButton === Qt.MiddleButton) {
            TrayService.secondaryActivate(trayItem.id, position)
            selected()
        } else {
            TrayService.activate(trayItem.id, position)
            selected()
        }
    }

    Keys.onReturnPressed: trigger(Qt.LeftButton)
    Keys.onSpacePressed: trigger(Qt.LeftButton)
    Keys.onMenuPressed: trigger(Qt.RightButton)

    RowLayout {
        id: content
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 7
        spacing: 8

        Item {
            Layout.preferredWidth: 20
            Layout.preferredHeight: 20

            NIcon {
                anchors.centerIn: parent
                visible: image.status !== Image.Ready
                name: "application-x-executable-symbolic"
                tint: Theme.textColor
                size: 18
            }

            Image {
                id: image
                anchors.fill: parent
                source: button.trayItem.icon
                fillMode: Image.PreserveAspectFit
            }

            Image {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                width: 11
                height: 11
                source: button.trayItem.overlay
                fillMode: Image.PreserveAspectFit
            }

            Rectangle {
                visible: button.trayItem.attention
                anchors.top: parent.top
                anchors.right: parent.right
                width: 6
                height: 6
                radius: 3
                color: Theme.accentColor
            }
        }

        Text {
            Layout.fillWidth: true
            visible: button.showLabel
            text: button.trayItem.title
            textFormat: Text.PlainText
            color: Theme.textColor
            font.pixelSize: 13
            elide: Text.ElideRight
        }
    }

    MouseArea {
        id: pointer
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        cursorShape: Qt.PointingHandCursor
        hoverEnabled: true
        onClicked: mouse => button.trigger(mouse.button, mouse.x, mouse.y)
        onWheel: wheel => {
            const vertical = Math.abs(wheel.angleDelta.y) >= Math.abs(wheel.angleDelta.x)
            const delta = vertical ? wheel.angleDelta.y : wheel.angleDelta.x
            if (delta)
                TrayService.scroll(button.trayItem.id, delta, vertical ? "vertical" : "horizontal")
        }
    }

    ToolTip {
        visible: !button.showLabel && pointer.containsMouse && button.trayItem.title.length > 0
        delay: 700
        timeout: 2800
        text: button.trayItem.title
        contentItem: Text {
            text: button.trayItem.title
            textFormat: Text.PlainText
            color: Theme.textColor
        }
        background: Rectangle {
            color: Theme.panelColor
            radius: 8
            border.color: Theme.borderColor
        }
    }
}
