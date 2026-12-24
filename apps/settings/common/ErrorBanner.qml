import QtQuick
import QtQuick.Layouts

import NashiKit

// Une erreur dans une page, en Calme : une phrase couleur danger, sans
// boîte ; apparaît avec show(message), s'efface seule au bout de 8 s (ou
// sur « compris »).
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

    color: "transparent"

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
            leftMargin: 0
            rightMargin: 0
        }

        spacing: 18

        Text {
            Layout.fillWidth: true

            text: banner.message
            color: Theme.dangerColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
        }

        NWindowButton {
            text: qsTr("compris")
            Accessible.name: qsTr("Masquer le message")
            onClicked: banner.message = ""
        }
    }
}
