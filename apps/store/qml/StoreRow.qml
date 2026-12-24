pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Une rangée du Store (design/calme/logiciels.html, .row) : le nom et ce
// que c'est à gauche, la source et la taille à droite, en pâle. Au survol,
// l'info laisse la place aux verbes ; un trait de lumière suit une
// opération en cours.
Item {
    id: row

    property string name
    property string kind
    property string info
    property bool accentInfo: false
    // Une source à regarder de près : non vérifiée, ou l'AUR
    property bool warnInfo: false
    // [{ label, act }]
    property var verbs: []
    property bool busy: false
    property bool large: false
    // -1 : rien en cours ou pas mesurable ; sinon 0…1
    property real progress: -1

    // Les verbes viennent au survol, ou quand le clavier est dans la rangée
    readonly property bool hovered: hover.hovered || Theme.within(Window.activeFocusItem, row)

    signal opened()
    signal verb(string act)

    implicitHeight: large ? 52 : 46

    HoverHandler {
        id: hover
    }

    Item {
        id: content

        anchors.fill: parent
        anchors.leftMargin: row.hovered ? 8 : 0

        Behavior on anchors.leftMargin {
            NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic }
        }

        // Le nom, puis ce que c'est, coupé s'il manque de place
        Text {
            id: nameText

            readonly property real room: content.width - (words.visible ? words.width : info.width) - 30

            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, room)
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: row.name
            color: Theme.textColor
            font.pixelSize: Theme.scaled(row.large ? 17 : 15)
            font.weight: row.large ? Font.Light : Font.Normal

            NPress { onClicked: row.opened() }
        }
        Text {
            anchors.left: nameText.right
            anchors.leftMargin: 10
            anchors.baseline: nameText.baseline
            width: Math.max(0, nameText.room - nameText.width - 10)
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: row.kind
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }

        Text {
            id: info

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: !words.visible
            textFormat: Text.PlainText
            text: row.info
            color: row.accentInfo ? Theme.accentColor : row.warnInfo ? Theme.warmColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        Row {
            id: words

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: row.hovered && !row.busy && row.verbs.length > 0
            spacing: 16

            Repeater {
                model: row.verbs

                delegate: AbstractButton {
                    id: word

                    required property var modelData

                    padding: 2
                    focusPolicy: Qt.TabFocus
                    Accessible.name: modelData.label
                    onClicked: row.verb(modelData.act)

                    contentItem: Text {
                        text: word.modelData.label
                        color: word.hovered || word.visualFocus ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                        font.underline: word.visualFocus

                        Behavior on color {
                            ColorAnimation { duration: Theme.motionFast }
                        }
                    }
                    background: null
                }
            }
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.lineColor
    }
    // Pas mesurable : la lumière respire au lieu d'avancer
    Rectangle {
        anchors.bottom: parent.bottom
        visible: row.busy
        width: row.progress >= 0 ? parent.width * Math.min(1, row.progress) : parent.width * 0.18
        height: 1
        color: Theme.accentColor

        Behavior on width {
            NumberAnimation { duration: Theme.motionNormal }
        }
        SequentialAnimation on opacity {
            running: row.busy && row.progress < 0
            loops: Animation.Infinite
            NumberAnimation { from: 1; to: 0.25; duration: 900 }
            NumberAnimation { from: 0.25; to: 1; duration: 900 }
        }
    }
}
