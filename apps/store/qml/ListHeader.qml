pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Au-dessus de la liste : les catégories, une idée à essayer et les ensembles
// quand on découvre ; « tout mettre à jour » ; ou qu'il n'y a rien
Column {
    id: header

    required property var store
    property string page: "discover"
    property string category: "all"
    property string filter: ""
    property var set: null
    // Combien de rangées sous cet en-tête
    property int count: 0

    readonly property bool browsing: page === "discover" && filter === "" && !set

    signal categoryChosen(string category)
    signal opened(string id)
    signal setOpened(var set)

    spacing: 0

    // Les catégories, en mots
    Flow {
        width: parent.width
        visible: header.browsing
        spacing: 18
        bottomPadding: 22

        Repeater {
            model: header.store.categories()

            delegate: AbstractButton {
                id: chip

                required property string modelData
                readonly property bool current: header.category === modelData

                padding: 0
                focusPolicy: Qt.TabFocus
                onClicked: header.categoryChosen(modelData)
                contentItem: Text {
                    text: header.store.categoryLabel(chip.modelData)
                    color: chip.current || chip.hovered || chip.visualFocus ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody
                    font.underline: chip.visualFocus
                }
                background: Rectangle {
                    y: parent.height + 2
                    height: 1
                    width: parent.width
                    color: chip.current ? Theme.lineColor : "transparent"
                }
            }
        }
    }

    // « À essayer · Krita, dessin. »
    Row {
        id: hint

        readonly property var pick: header.store.revision >= 0 ? header.store.pick() : ({})

        visible: header.browsing && header.category === "all" && pick.id !== undefined
        bottomPadding: 6
        spacing: 0

        Text {
            text: qsTr("À essayer · ")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(17)
            font.weight: Font.Light
        }
        Text {
            textFormat: Text.PlainText
            text: hint.pick.name ?? ""
            color: Theme.textColor
            font.pixelSize: Theme.scaled(17)
            font.weight: Font.Light

            NPress { onClicked: header.opened(hint.pick.id) }
            Rectangle {
                y: parent.height
                width: parent.width
                height: 1
                color: Theme.lineColor
            }
        }
        Text {
            textFormat: Text.PlainText
            text: hint.pick.kind ? qsTr(", %1.").arg(hint.pick.kind) : "."
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(17)
            font.weight: Font.Light
        }
    }

    StoreHeading {
        visible: header.browsing && header.category === "all"
        text: qsTr("les ensembles")
    }
    Repeater {
        model: header.browsing && header.category === "all" && header.store.revision >= 0 ? header.store.sets() : []

        delegate: StoreRow {
            required property var modelData

            width: header.width
            large: true
            name: modelData.name
            kind: modelData.missing > 0 ? qsTr("%n à installer", "", modelData.missing) : qsTr("tout est là")
            info: modelData.apps
            verbs: modelData.missing > 0
                ? [{ label: qsTr("installe l’ensemble"), act: "install" }, { label: qsTr("voir"), act: "see" }]
                : [{ label: qsTr("voir"), act: "see" }]
            onOpened: header.setOpened(modelData)
            onVerb: what => {
                if (what === "install")
                    header.store.installSet(modelData.id)
                else
                    header.setOpened(modelData)
            }
        }
    }

    StoreHeading {
        visible: header.browsing && header.category === "all"
        text: qsTr("tous les logiciels")
    }
    StoreHeading {
        visible: !!header.set
        text: header.set ? qsTr("l’ensemble %1").arg(header.set.name) : ""
        topPadding: 0
    }

    // Les mises à jour : tout d'un mot
    Row {
        visible: header.page === "updates" && header.count > 0
        bottomPadding: 8

        Text {
            text: qsTr("%n logiciel(s) · ", "", header.count)
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(17)
            font.weight: Font.Light
        }
        Text {
            text: qsTr("tout mettre à jour")
            color: Theme.textColor
            font.pixelSize: Theme.scaled(17)
            font.weight: Font.Light

            NPress { onClicked: header.store.updateAll() }
            Rectangle {
                y: parent.height
                width: parent.width
                height: 1
                color: Theme.lineColor
            }
        }
    }

    Text {
        visible: header.store.ready && header.count === 0
        topPadding: 14
        text: header.page === "updates" ? (header.store.checking ? qsTr("je regarde…") : qsTr("tout est à jour"))
            : header.page === "installed" ? qsTr("rien d’installé ici")
            : qsTr("rien pour « %1 » · essaie « navigateur », « dessin », « jeux »").arg(header.filter)
        color: Theme.subtleTextColor
        font.pixelSize: Theme.fontBody
    }
}
