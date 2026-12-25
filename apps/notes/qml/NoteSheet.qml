pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Une note posée sur la page : son titre et le début de son texte, qui
// s'efface quand il y en a plus. Plus elle est ancienne, plus elle est petite.
Item {
    id: sheet

    property string title
    property bool untitled: false
    property string body
    property string when
    // 0 : aujourd'hui ; 1 : cette semaine ; 2 : plus tôt
    property int age: 0
    // La feuille du clavier
    property bool current: false

    readonly property bool lit: hover.hovered || current

    signal opened()
    signal forgotten()
    signal menuRequested(real x, real y)

    height: heading.height + words.anchors.topMargin + words.height + foot.anchors.topMargin + foot.height

    Accessible.role: Accessible.Button
    Accessible.name: title
    Accessible.description: when
    Accessible.focused: current
    Accessible.onPressAction: opened()

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: sheet.opened() }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: eventPoint => sheet.menuRequested(eventPoint.position.x, eventPoint.position.y)
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -10
        radius: Theme.radiusMedium
        color: sheet.lit ? Theme.veilColor : "transparent"
        border.width: sheet.current ? 1 : 0
        border.color: Theme.outlineColor
    }

    Text {
        id: heading

        width: parent.width
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 1
        text: sheet.title
        color: sheet.untitled ? Theme.mutedTextColor : Theme.textColor
        font.pixelSize: Theme.scaled([23, 18, 15][sheet.age])
        font.weight: Font.Light
    }

    Text {
        id: words

        anchors.top: heading.bottom
        anchors.topMargin: text === "" ? 0 : [8, 6, 4][sheet.age]
        width: parent.width
        height: text === "" ? 0 : implicitHeight
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        elide: Text.ElideRight
        maximumLineCount: [6, 5, 3][sheet.age]
        lineHeight: 1.25
        // Sans les lignes vides : la place est pour les mots
        text: sheet.body.slice(0, 600).trim().replace(/\s*\n\s*/g, "\n")
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled([15, 13, 12][sheet.age])

        // Il y en a plus : la dernière ligne s'efface dans le papier
        Rectangle {
            id: fade

            readonly property color paper: sheet.lit ? Qt.tint(Theme.windowColor, Theme.veilColor) : Theme.windowColor

            visible: words.truncated
            anchors.bottom: parent.bottom
            width: parent.width
            height: words.height / words.lineCount * 1.6
            gradient: Gradient {
                GradientStop { position: 0; color: Theme.withAlpha(fade.paper, 0) }
                GradientStop { position: 1; color: fade.paper }
            }
        }
    }

    Item {
        id: foot

        anchors.top: words.bottom
        anchors.topMargin: 8
        width: parent.width
        height: moment.implicitHeight

        Text {
            id: moment

            visible: !sheet.lit
            width: parent.width
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: sheet.when
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontCaption
        }

        // Au survol : les verbes de la note
        Row {
            visible: sheet.lit
            spacing: 16

            Repeater {
                model: [qsTr("ouvre"), qsTr("efface")]

                delegate: Text {
                    id: verb

                    required property string modelData
                    required property int index

                    text: modelData
                    color: press.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontCaption
                    NPress {
                        id: press
                        activeFocusOnTab: false
                        onClicked: verb.index === 1 ? sheet.forgotten() : sheet.opened()
                    }
                }
            }
        }
    }
}
