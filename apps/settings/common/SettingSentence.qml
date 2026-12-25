pragma ComponentBehavior: Bound

import QtQuick

import NashiKit

// Un réglage dit en une phrase. Les mots entre accolades se changent : un clic
// ouvre les autres choix juste dessous, un autre les referme.
//
//   SettingSentence {
//       text: qsTr("Le texte est de taille {size}.")
//       words: ({ size: { label: "normale", selected: "100",
//                         choices: [{ id, label }], choose: id => … } })
//   }
//
// Un mot avec « go » au lieu de « choices » mène ailleurs.
Column {
    id: sentence

    property string text
    property var words: ({})
    property string openWord: ""

    // Ce que dit la phrase, mots compris : pour la recherche
    readonly property string plain: text.replace(/\{(\w+)\}/g, (all, key) => words[key]?.label ?? "")

    // Un autre mot s'ouvre : la page ferme celui des autres phrases
    signal opened()

    // { text } ou { key, after } ; la ponctuation reste avec son mot
    readonly property var pieces: {
        const pieces = []
        for (const part of text.split(/(\{\w+\}[^\s{]*)/)) {
            const word = part.match(/^\{(\w+)\}(.*)$/)
            if (word)
                pieces.push({ key: word[1], after: word[2], text: "" })
            else
                part.split(/(?<=\s)/).filter(bit => bit !== "").forEach(bit => pieces.push({ key: "", after: "", text: bit }))
        }
        return pieces
    }

    function press(key) {
        const word = words[key]
        if (word.go) {
            word.go()
            return
        }
        openWord = openWord === key ? "" : key
        if (openWord !== "")
            opened()
    }

    width: parent?.width ?? 0
    spacing: 0

    component Ink: Text {
        textFormat: Text.PlainText
        color: Theme.textColor
        font.pixelSize: Theme.scaled(21)
        font.weight: Font.Light
        lineHeight: 1.45
        verticalAlignment: Text.AlignVCenter
    }

    Flow {
        width: parent.width

        Repeater {
            // Le nombre seul : un mot qui change ne refait pas la phrase, et
            // le clavier y reste
            model: sentence.pieces.length

            delegate: Row {
                id: piece

                required property int index
                readonly property var part: sentence.pieces[index] ?? { key: "", after: "", text: "" }
                readonly property var word: part.key !== "" ? sentence.words[part.key] ?? null : null

                Ink {
                    visible: piece.part.key === ""
                    width: Math.min(implicitWidth, sentence.width)
                    wrapMode: Text.Wrap
                    text: piece.part.text
                }
                Ink {
                    id: label

                    visible: piece.part.key !== ""
                    width: Math.min(implicitWidth, sentence.width - Theme.scaled(20))
                    wrapMode: Text.Wrap
                    text: piece.word?.label ?? ""
                    color: Theme.accentTextColor
                    opacity: piece.word?.enabled === false ? Theme.disabledOpacity : 1

                    Rectangle {
                        y: label.baselineOffset + Theme.scaled(10)
                        width: parent.width
                        height: 1
                        color: press.lit || sentence.openWord === piece.part.key ? Theme.accentTextColor : Theme.trackColor
                    }
                    NPress {
                        id: press
                        reach: 0
                        enabled: piece.part.key !== "" && piece.word?.enabled !== false
                        // La phrase entière : le mot seul ne dit pas ce qu'il règle
                        name: sentence.plain
                        role: piece.word?.go ? Accessible.Link : Accessible.ButtonDropDown
                        onClicked: sentence.press(piece.part.key)
                    }
                }
                Ink {
                    id: after
                    visible: piece.part.after !== ""
                    text: piece.part.after
                }
            }
        }
    }

    Flow {
        width: parent.width
        visible: sentence.openWord !== ""
        spacing: 22
        topPadding: 2
        bottomPadding: 14

        Repeater {
            model: sentence.words[sentence.openWord]?.choices ?? []

            delegate: Text {
                id: choice

                required property var modelData
                readonly property var word: sentence.words[sentence.openWord]
                readonly property bool chosen: modelData.on ?? String(modelData.id) === String(word?.selected)

                width: Math.min(implicitWidth, sentence.width)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: modelData.label
                color: chosen || choicePress.lit ? Theme.textColor : Theme.mutedTextColor
                font.pixelSize: Theme.scaled(15)

                Rectangle {
                    y: parent.height + 2
                    width: parent.width
                    height: 1
                    color: Theme.accentTextColor
                    visible: choice.chosen
                }
                NPress {
                    id: choicePress
                    role: Accessible.RadioButton
                    checked: choice.chosen
                    onClicked: {
                        const word = choice.word
                        const id = choice.modelData.id
                        sentence.openWord = ""
                        word.choose(id)
                    }
                }
            }
        }
    }
}
