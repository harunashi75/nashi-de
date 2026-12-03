import QtQuick
import QtQuick.Layouts

import NashiKit

// Bandeau d'erreur dans une page : apparaît avec show(message) et
// s'efface seul au bout de 8 s (ou au clic sur ×).
Rectangle {
    id: banner

    property string message: ""

    function show(text) {
        message = text
        hideTimer.restart()
    }

    Layout.fillWidth: true
    implicitHeight: visible ? row.implicitHeight + 22 : 0

    visible: message !== ""

    radius: 16

    color: Qt.rgba(1, 100 / 255, 124 / 255, Theme.darkMode ? 0.16 : 0.12)
    border.width: 1
    border.color: Qt.rgba(1, 100 / 255, 124 / 255, 0.35)

    Timer {
        id: hideTimer

        interval: 8000
        onTriggered: banner.message = ""
    }

    RowLayout {
        id: row

        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: 14
            rightMargin: 10
        }

        spacing: 10

        NIcon {
            name: "messagebox_warning-symbolic"
            tint: Theme.dangerColor
            size: 16
        }

        Text {
            Layout.fillWidth: true

            text: banner.message
            color: Theme.textColor
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        NWindowButton {
            iconSource: "qrc:/qt/qml/NashiKit/icons/window-close.svg"
            Accessible.name: "Masquer le message"
            danger: true
            onClicked: banner.message = ""
        }
    }
}
