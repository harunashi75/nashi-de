import QtQuick
import NashiUI
import NashiKit

// Une réponse de la ligne : du texte, rien d'autre. La ligne choisie est à
// l'encre, les autres en retrait
Item {
    id: row

    property string title
    property string subtitle
    property bool current: false
    // Le choix en cours d'un réglage, et la couleur d'accent montrée
    property bool active: false
    property string swatch
    // Un second mot, cliquable à part : « quitter »
    property string extra
    // Sans fond, l'Aura est derrière : le gris pâle s'y perdrait
    property bool bare: false

    signal activated()
    signal extraActivated()

    height: 36
    Accessible.role: Accessible.Button
    Accessible.name: title
    Accessible.focused: current
    Accessible.onPressAction: row.activated()

    Rectangle {
        id: swatchDot
        anchors.verticalCenter: parent.verticalCenter
        x: 2
        visible: row.swatch !== ""
        width: visible ? 9 : 0
        height: 9
        radius: 4.5
        color: Theme.accents[row.swatch] ?? "transparent"
    }
    Text {
        anchors {
            left: swatchDot.right
            right: detail.left
            leftMargin: row.swatch !== "" ? 10 : 0
            rightMargin: 16
            verticalCenter: parent.verticalCenter
        }
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: row.title
        color: row.current || rowMouse.containsMouse ? Calme.ink : Calme.soft
        font { family: Calme.font; pixelSize: Theme.scaled(16) }
        Behavior on color { ColorAnimation { duration: Calme.fast } }
    }
    Text {
        id: detail
        anchors {
            right: extraWord.left
            rightMargin: row.extra !== "" ? 20 : 0
            verticalCenter: parent.verticalCenter
        }
        width: Math.min(implicitWidth, row.width * 0.4)
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        text: row.active ? "✓  " + row.subtitle : row.subtitle
        color: row.active ? Calme.light : row.bare ? Calme.soft : Calme.faint
        font { family: Calme.font; pixelSize: Theme.scaled(13) }
    }

    MouseArea {
        id: rowMouse

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: row.activated()
    }

    Text {
        id: extraWord
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        width: row.extra !== "" ? implicitWidth : 0
        textFormat: Text.PlainText
        text: row.extra
        color: extraMouse.containsMouse ? Calme.ink : Calme.faint
        font { family: Calme.font; pixelSize: Theme.scaled(13) }
        Accessible.role: Accessible.Button
        Accessible.name: row.extra + " " + row.title
        Accessible.onPressAction: row.extraActivated()

        MouseArea {
            id: extraMouse

            anchors { fill: parent; margins: -8 }
            enabled: row.extra !== ""
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: row.extraActivated()
        }
    }
}
