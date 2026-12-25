pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Au-dessus des colonnes : les catégories, un logiciel mis en avant et les
// ensembles quand on découvre ; les mises à jour ; ou qu'il n'y a rien
Column {
    id: header

    required property var store
    // La fenêtre : ce qu'on lit et ce qu'on peut faire d'un logiciel
    required property var host
    property string page: "discover"
    property string category: "all"
    property string filter: ""
    property var set: null
    // Ce qui suit cet en-tête
    property var apps: []
    property int columns: 3
    property int gap: 36

    readonly property bool browsing: page === "discover" && filter === "" && !set
    readonly property bool front: browsing && category === "all"
    // Les mises à jour tiennent en une phrase : pas de colonnes dessous
    readonly property string leading: lead.visible ? lead.pick.id : ""
    readonly property bool told: page === "updates" && updates.resting

    signal categoryChosen(string category)
    signal opened(string id)
    signal setOpened(var set)
    signal updateFailed()

    spacing: 0

    // Les catégories, en mots
    Flow {
        width: parent.width
        visible: header.browsing
        spacing: 18
        bottomPadding: 34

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
                    y: parent.height + 3
                    height: 1
                    width: parent.width
                    color: chip.current ? Theme.accentColor : "transparent"
                }
            }
        }
    }

    // À essayer : un logiciel, en grand, avec sa phrase
    Item {
        id: lead

        readonly property var pick: header.front && header.store.revision >= 0 ? header.store.pick() : ({})

        width: parent.width
        visible: header.front && pick.id !== undefined
        height: visible ? inside.y + inside.height : 0

        NMarginNote {
            id: leadNote
            y: aside ? Theme.scaled(32) : 0
            text: qsTr("à essayer")
        }
        Column {
            id: inside

            y: leadNote.room
            width: parent.width

            Text {
                width: Math.min(implicitWidth, parent.width)
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: lead.pick.name ?? ""
                color: Theme.textColor
                font.pixelSize: Theme.scaled(54)
                font.weight: Font.ExtraLight

                NPress { onClicked: header.opened(lead.pick.id) }
            }
            Text {
                width: Math.min(parent.width, Theme.scaled(560))
                topPadding: 6
                bottomPadding: 16
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                lineHeight: 1.25
                text: lead.pick.summary ?? ""
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(20)
                font.weight: Font.Light
            }
            Row {
                spacing: 22

                Repeater {
                    model: lead.visible && !lead.pick.busy ? header.host.cardVerbsOf(lead.pick) : []

                    delegate: Text {
                        id: leadVerb

                        required property var modelData
                        required property int index

                        text: modelData.label
                        color: leadPress.lit ? Theme.textColor : index === 0 ? Theme.accentColor : Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(15)
                        NPress {
                            id: leadPress
                            name: leadVerb.text + " " + lead.pick.name
                            onClicked: header.host.act(lead.pick.id, leadVerb.modelData.act)
                        }
                    }
                }
            }
            Text {
                topPadding: 10
                textFormat: Text.PlainText
                text: lead.visible ? header.host.infoOf(lead.pick) : ""
                color: lead.pick.unverified || lead.pick.aur ? Theme.warmColor : Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }
        }
    }

    StoreNote {
        visible: header.front && sets.count > 0
        above: lead.visible ? 44 : 0
        text: qsTr("les ensembles")
    }
    Grid {
        visible: header.front && sets.count > 0
        width: parent.width
        columns: header.columns
        columnSpacing: header.gap
        rowSpacing: 26

        Repeater {
            id: sets

            model: header.front && header.store.revision >= 0 ? header.store.sets() : []

            delegate: StoreCard {
                required property var modelData

                width: (header.width - (header.columns - 1) * header.gap) / header.columns
                name: modelData.name
                sentence: modelData.apps
                info: modelData.missing > 0 ? qsTr("%n à installer", "", modelData.missing) : qsTr("tout est là")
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
    }

    StoreNote {
        visible: header.front && header.apps.length > 0
        above: lead.visible || sets.count > 0 ? 48 : 0
        text: qsTr("le reste")
    }
    Text {
        visible: !!header.set
        bottomPadding: 26
        textFormat: Text.PlainText
        text: header.set ? qsTr("l’ensemble %1").arg(header.set.name) : ""
        color: Theme.textColor
        font.pixelSize: Theme.scaled(24)
        font.weight: Font.Light
    }

    // Les mises à jour : une phrase, puis tout d'un mot
    UpdatesHeader {
        id: updates

        width: parent.width
        visible: header.page === "updates"
        store: header.store
        apps: header.apps
        onOpened: id => header.opened(id)
        onFailed: header.updateFailed()
    }

    Text {
        visible: header.store.ready && header.apps.length === 0 && header.page !== "updates"
        width: parent.width
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: header.page === "installed" ? qsTr("rien d’installé ici")
            : qsTr("rien pour « %1 » · essaie « navigateur », « dessin », « jeux »").arg(header.filter)
        color: Theme.subtleTextColor
        font.pixelSize: Theme.fontBody
    }
}
