pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Un logiciel (ou un ensemble) en colonne : son nom, une phrase, puis en
// petit d'où il vient et ce qu'il pèse. Au survol, les verbes prennent la
// place de l'info ; un trait de lumière suit une opération en cours.
Item {
    id: card

    property string name
    property string sentence
    property string info
    property bool accentInfo: false
    // Une source à regarder de près : non vérifiée, ou l'AUR
    property bool warnInfo: false
    // [{ label, act }], le plus utile d'abord
    property var verbs: []
    property bool busy: false
    // -1 : rien en cours ou pas mesurable ; sinon 0…1
    property real progress: -1
    // Sans phrase, la colonne se resserre
    property bool brief: false

    readonly property bool open: (hover.hovered || Theme.within(Window.activeFocusItem, card))
        && !busy && verbs.length > 0

    signal opened()
    signal verb(string act)

    implicitHeight: title.height + (brief ? 0 : 2 + body.height) + 5 + small.height

    HoverHandler { id: hover }

    Text {
        id: title

        width: Math.min(implicitWidth, parent.width)
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: card.name
        color: hover.hovered ? Theme.accentColor : Theme.textColor
        font.pixelSize: Theme.scaled(19)
        font.weight: Font.Light
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }

        NPress { onClicked: card.opened() }
    }
    // Deux lignes, toujours : les colonnes restent alignées
    Item {
        id: body

        y: title.height + 2
        width: parent.width
        height: Math.ceil(metrics.height * 1.2 * 2)
        visible: !card.brief

        FontMetrics { id: metrics; font: sentence.font }
        Text {
            id: sentence

            width: parent.width
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            lineHeight: 1.15
            text: card.sentence
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
        TapHandler { onTapped: card.opened() }
    }
    Text {
        id: small

        anchors.bottom: parent.bottom
        width: parent.width
        opacity: card.open ? 0 : 1
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: card.info
        color: card.accentInfo ? Theme.accentColor : card.warnInfo ? Theme.warmColor : Theme.subtleTextColor
        font.pixelSize: Theme.fontSmall
    }
    Row {
        id: words

        anchors.bottom: parent.bottom
        opacity: card.open ? 1 : 0
        enabled: !card.busy
        spacing: 16

        Repeater {
            model: card.verbs

            delegate: Text {
                id: word

                required property var modelData
                required property int index

                text: modelData.label
                color: press.lit ? Theme.textColor : index === 0 ? Theme.accentColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
                NPress { id: press; name: word.text + " " + card.name; onClicked: card.verb(word.modelData.act) }
            }
        }
    }

    // Pas mesurable : la lumière respire au lieu d'avancer
    Rectangle {
        y: parent.height + 5
        visible: card.busy
        width: card.progress >= 0 ? parent.width * Math.min(1, card.progress) : parent.width * 0.18
        height: 1
        color: Theme.accentColor

        Behavior on width { NumberAnimation { duration: Theme.motionNormal } }
        SequentialAnimation on opacity {
            running: card.busy && card.progress < 0 && !Theme.reduceMotion
            loops: Animation.Infinite
            NumberAnimation { from: 1; to: 0.25; duration: 900 }
            NumberAnimation { from: 0.25; to: 1; duration: 900 }
        }
    }
}
