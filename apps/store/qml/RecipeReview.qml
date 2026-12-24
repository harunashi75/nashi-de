pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Des recettes (PKGBUILD) à lire : elles ont changé depuis la dernière fois, ou
// l'installation les fait venir en plus de celle qu'on a lue
Column {
    id: review

    // On l'a déjà construite : seulement ce qui change
    property bool known: false
    // Celles que l'installation fait venir de l'AUR
    property bool installing: false
    property var changes: []

    signal accepted()

    spacing: 10
    bottomPadding: 26

    Text {
        width: parent.width
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        text: review.installing
            ? qsTr("Ce logiciel en installe d’autres depuis l’AUR. Voici leurs recettes ; rien ne se construit sans ton oui.")
            : review.known
            ? qsTr("Sa recette a changé depuis la dernière fois. Voici ce qui change ; rien ne se construit sans ton oui.")
            : qsTr("Je n’ai encore jamais construit cette recette. La voici en entier ; rien ne se construit sans ton oui.")
        color: Theme.textColor
        lineHeight: 1.35
        font.pixelSize: Theme.scaled(15)
        font.weight: Font.Light
    }
    Repeater {
        model: review.changes

        delegate: Column {
            id: changedFile

            required property var modelData

            width: review.width
            topPadding: 8
            spacing: 6

            Text {
                width: parent.width
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                text: [changedFile.modelData.name, changedFile.modelData.note].filter(x => !!x).join(" · ")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            Repeater {
                model: changedFile.modelData.blocks

                delegate: Text {
                    required property var modelData

                    x: 16
                    width: changedFile.width - 16
                    textFormat: Text.PlainText
                    wrapMode: Text.WrapAnywhere
                    text: modelData.text
                    color: modelData.kind === "added" ? Theme.accentColor
                        : modelData.kind === "removed" ? Theme.dangerColor
                        : modelData.kind === "new" ? Theme.mutedTextColor : Theme.subtleTextColor
                    lineHeight: 1.35
                    font.family: "monospace"
                    font.pixelSize: Theme.scaled(13)
                }
            }
        }
    }
    AbstractButton {
        id: acceptVerb

        padding: 0
        topPadding: 10
        focusPolicy: Qt.TabFocus
        Accessible.name: acceptLabel.text
        onClicked: review.accepted()

        contentItem: Text {
            id: acceptLabel

            text: review.installing ? qsTr("j’ai lu, installe") : qsTr("j’ai lu, mets à jour")
            color: Theme.textColor
            font.pixelSize: Theme.scaled(16)
            font.underline: acceptVerb.visualFocus
        }
        background: Rectangle {
            y: parent.height + 3
            height: 1
            width: parent.width
            color: Theme.accentColor
            opacity: acceptVerb.hovered || acceptVerb.visualFocus ? 1 : 0.6
        }
    }
}
