pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Ce qui a une nouvelle version, en une phrase dont les noms s'ouvrent
Flow {
    id: sentence

    // Les logiciels : [{ id, name, review }]
    property var apps: []
    // Le système : [{ id, name }]
    property var parts: []

    signal opened(string id)
    signal partOpened(string id)

    readonly property int most: 12
    property bool everything: false

    // [{ text, after, app, part, warm }] : un morceau tient d'un seul tenant
    readonly property var pieces: {
        const names = apps.map(app => ({ text: app.name, app: app.id, warm: app.review === true }))
        const shownNames = everything || names.length <= most + 1 ? names : names.slice(0, most)
        const all = shownNames.concat(parts.map(part => ({ text: part.name, part: part.id })))
        if (shownNames.length < names.length)
            all.push({ text: qsTr("%n autre(s)", "", names.length - shownNames.length), more: true })
        const words = qsTr("%n chose(s) ont une nouvelle version :", "", names.length + parts.length)
            .split(" ").map(word => ({ text: word, after: " " }))
        // Le deux-points ne passe pas seul à la ligne
        if (words.length > 1 && words[words.length - 1].text === ":") {
            words.pop()
            words[words.length - 1].after = "\u00a0: "
        }
        all.forEach((name, i) => {
            const mark = name.warm ? " (" + qsTr("recette à lire") + ")" : ""
            name.after = mark + (i === all.length - 1 ? "." : i === all.length - 2 ? " " + qsTr("et") + " " : ", ")
            words.push(name)
        })
        return words
    }

    Repeater {
        model: sentence.pieces

        delegate: Row {
            id: piece

            required property var modelData
            readonly property bool link: !!(modelData.app || modelData.part || modelData.more)

            Text {
                id: word

                textFormat: Text.PlainText
                text: piece.modelData.text
                color: piece.link ? Theme.accentColor : Theme.textColor
                font.pixelSize: Theme.scaled(24)
                font.weight: Font.Light
                lineHeight: 1.35

                Rectangle {
                    y: word.baselineOffset + 5
                    width: parent.width
                    height: 1
                    visible: piece.link
                    color: press.lit ? Theme.accentColor : Theme.lineColor
                }
                NPress {
                    id: press
                    enabled: piece.link
                    onClicked: {
                        if (piece.modelData.more)
                            sentence.everything = true
                        else if (piece.modelData.app)
                            sentence.opened(piece.modelData.app)
                        else
                            sentence.partOpened(piece.modelData.part)
                    }
                }
            }
            Text {
                textFormat: Text.PlainText
                text: piece.modelData.after
                color: Theme.textColor
                font: word.font
                lineHeight: word.lineHeight
            }
        }
    }
}
