pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// La fiche d'un logiciel : ses verbes, d'où il vient, la recette s'il est de l'AUR,
// ce qu'il fait et ce qu'il peut toucher
Flickable {
    id: sheetView

    property var app: ({})
    property var verbs: []
    // Où en est ce qui s'installe ou se retire
    property string info: ""
    property bool recipeShown: false

    signal acted(string what, string source)
    signal recipeToggled()
    signal recipeAccepted()

    clip: true
    contentHeight: sheetColumn.implicitHeight + 30
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: NScrollBar {}

    Column {
        id: sheetColumn

        // Plusieurs sources : à la personne de choisir, la première est conseillée
        readonly property bool choosing: !!sheetView.app.choice && !sheetView.app.busy
        readonly property var paragraphs: (sheetView.app.paragraphs ?? []).filter(p => !p.startsWith("· "))
        readonly property var features: (sheetView.app.paragraphs ?? []).filter(p => p.startsWith("· ")).map(p => p.slice(2))

        width: sheetView.width - 20
        spacing: 0

        Text {
            width: parent.width
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: [sheetView.app.kind, sheetView.app.categoryLabel].filter(x => !!x).join(" · ")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(15)
        }
        Text {
            width: parent.width
            topPadding: 2
            bottomPadding: unverifiedText.visible ? 6 : 24
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: [sheetView.app.sourceLabel,
                   sheetView.app.verified ? qsTr("éditeur vérifié") : sheetView.app.unverified ? qsTr("éditeur non vérifié") : "",
                   sheetView.app.version ? qsTr("version %1").arg(sheetView.app.version) : "",
                   sheetView.app.size, sheetView.app.license]
                .filter(x => !!x).join(" · ")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }

        Text {
            id: unverifiedText

            visible: !!sheetView.app.unverified
            width: parent.width
            bottomPadding: 24
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: qsTr("Non vérifié : l’éditeur n’a pas prouvé à Flathub que ce paquet est le sien. Il peut avoir été fait par quelqu’un d’autre.")
            color: Theme.warmColor
            font.pixelSize: Theme.scaled(15)
            font.weight: Font.Light
        }

        // Les verbes de la fiche, ou la jauge
        Row {
            visible: !sheetView.app.busy
            spacing: 22
            bottomPadding: 8

            Repeater {
                model: sheetView.app.busy ? [] : sheetView.verbs.filter(v => v.act !== "see" && v.act !== "choose")

                delegate: AbstractButton {
                    id: sheetVerb

                    required property var modelData
                    required property int index

                    padding: 0
                    focusPolicy: Qt.TabFocus
                    Accessible.name: modelData.label
                    onClicked: sheetView.acted(modelData.act, "")

                    contentItem: Text {
                        text: sheetVerb.modelData.label
                        color: sheetVerb.index === 0 || sheetVerb.hovered || sheetVerb.visualFocus ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(16)
                        font.underline: sheetVerb.visualFocus
                    }
                    background: Rectangle {
                        y: parent.height + 3
                        height: 1
                        width: parent.width
                        color: sheetVerb.index === 0 ? Theme.accentColor : Theme.lineColor
                    }
                }
            }
            Text {
                visible: !!sheetView.app.installed
                topPadding: 3
                text: qsTr("installé")
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }
        }
        Column {
            visible: !!sheetView.app.busy
            spacing: 8
            bottomPadding: 8

            Text {
                text: sheetView.app.busy ? sheetView.info : ""
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            Rectangle {
                width: 380
                height: 1
                color: Theme.lineColor

                Rectangle {
                    height: 1
                    width: sheetView.app.progress >= 0 ? parent.width * sheetView.app.progress : parent.width * 0.18
                    color: Theme.accentColor

                    Behavior on width {
                        NumberAnimation { duration: Theme.motionNormal }
                    }
                }
            }
        }

        // D'où l'installer : chaque source, ce qu'elle change, et son verbe
        StoreHeading {
            visible: sheetColumn.choosing
            text: qsTr("d’où l’installer")
        }
        Repeater {
            model: sheetColumn.choosing ? sheetView.app.sources ?? [] : []

            delegate: Item {
                id: origin

                required property var modelData
                required property int index

                width: sheetColumn.width
                height: originTexts.implicitHeight + 22

                Column {
                    id: originTexts

                    anchors.left: parent.left
                    anchors.right: originVerb.left
                    anchors.rightMargin: 24
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 3

                    Text {
                        width: parent.width
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        text: [origin.modelData.label, origin.modelData.verified ? qsTr("éditeur vérifié") : origin.modelData.unverified ? qsTr("éditeur non vérifié") : "",
                               origin.index === 0 && !origin.modelData.unverified ? qsTr("conseillé") : "",
                               origin.modelData.version, origin.modelData.size].filter(x => !!x).join(" · ")
                        color: Theme.textColor
                        font.pixelSize: Theme.scaled(15)
                    }
                    Text {
                        width: parent.width
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        text: origin.modelData.about ?? ""
                        color: Theme.subtleTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                }
                AbstractButton {
                    id: originVerb

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    padding: 0
                    focusPolicy: Qt.TabFocus
                    Accessible.name: qsTr("installe depuis %1").arg(origin.modelData.label)
                    onClicked: sheetView.acted("install", origin.modelData.id)

                    contentItem: Text {
                        text: qsTr("installe")
                        color: origin.index === 0 || originVerb.hovered || originVerb.visualFocus ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(16)
                        font.underline: originVerb.visualFocus
                    }
                    background: Rectangle {
                        y: parent.height + 3
                        height: 1
                        width: parent.width
                        color: origin.index === 0 ? Theme.accentColor : Theme.lineColor
                    }
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: Theme.lineColor
                }
            }
        }

        Item { width: 1; height: 26 }

        // L'AUR : qui l'a écrit, et la recette à lire avant
        Text {
            visible: !!sheetView.app.notes
            width: parent.width
            bottomPadding: 6
            textFormat: Text.PlainText
            text: sheetView.app.notes ?? ""
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }
        Item {
            visible: !!sheetView.app.aur
            width: parent.width
            height: riskColumn.implicitHeight + 26

            Rectangle {
                width: 2
                height: riskColumn.implicitHeight
                color: Theme.warmColor
            }
            Column {
                id: riskColumn

                x: 18
                width: parent.width - 18
                spacing: 10

                Text {
                    text: qsTr("Attention")
                    color: Theme.warmColor
                    font.pixelSize: Theme.scaled(17)
                }
                Text {
                    width: parent.width
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    text: sheetView.app.warning ?? ""
                    color: Theme.textColor
                    lineHeight: 1.35
                    font.pixelSize: Theme.scaled(15)
                    font.weight: Font.Light
                }
                Row {
                    spacing: 22
                    bottomPadding: 4

                    // Lire d'abord : le verbe mis en avant
                    Repeater {
                        model: [{ label: sheetView.recipeShown ? qsTr("cache la recette") : qsTr("lis la recette"), act: "recipe" }]
                            .concat(sheetView.app.installed || sheetView.app.busy ? []
                                : [{ label: qsTr("installe quand même"), act: "install" }])

                        delegate: AbstractButton {
                            id: riskVerb

                            required property var modelData
                            required property int index

                            padding: 0
                            focusPolicy: Qt.TabFocus
                            Accessible.name: modelData.label
                            onClicked: modelData.act === "recipe" ? sheetView.recipeToggled() : sheetView.acted("install", "")

                            contentItem: Text {
                                text: riskVerb.modelData.label
                                color: riskVerb.index === 0 || riskVerb.hovered || riskVerb.visualFocus ? Theme.textColor : Theme.mutedTextColor
                                font.pixelSize: Theme.scaled(16)
                                font.underline: riskVerb.visualFocus
                            }
                            background: Rectangle {
                                y: parent.height + 3
                                height: 1
                                width: parent.width
                                color: riskVerb.index === 0 ? Theme.warmColor : Theme.lineColor
                            }
                        }
                    }
                }
            }
        }
        RecipeReview {
            visible: !!sheetView.app.review
            width: parent.width
            known: !!sheetView.app.recipeKnown
            installing: !!sheetView.app.recipeInstalls
            changes: sheetView.app.recipeChanges ?? []
            onAccepted: sheetView.recipeAccepted()
        }
        Item {
            visible: !!sheetView.app.aur && sheetView.recipeShown
            width: parent.width
            height: recipeText.implicitHeight + 8 + 18

            Rectangle {
                width: 1
                height: parent.height - 18
                color: Theme.lineColor
            }
            Text {
                id: recipeText

                x: 16
                y: 4
                width: parent.width - 16
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                text: sheetView.app.recipeRead ? sheetView.app.recipe : qsTr("je lis la recette…")
                color: Theme.mutedTextColor
                lineHeight: 1.35
                font.family: "monospace"
                font.pixelSize: Theme.scaled(13)
            }
        }

        Repeater {
            model: sheetColumn.paragraphs

            delegate: Text {
                required property string modelData

                width: sheetColumn.width
                bottomPadding: 16
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                text: modelData
                color: Theme.textColor
                opacity: 0.9
                lineHeight: 1.45
                font.pixelSize: Theme.scaled(16)
                font.weight: Font.Light
            }
        }

        StoreHeading {
            visible: (sheetView.app.permissions ?? []).length > 0
            text: qsTr("ce qu’il peut toucher")
        }
        Repeater {
            model: sheetView.app.permissions ?? []

            delegate: Item {
                id: permission

                required property var modelData

                width: sheetColumn.width
                height: 40

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: permission.modelData.what
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(15)
                }
                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: permission.modelData.reach
                    color: permission.modelData.wide ? Theme.warmColor
                        : permission.modelData.none ? Theme.subtleTextColor : Theme.textColor
                    font.pixelSize: Theme.scaled(15)
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: Theme.lineColor
                }
            }
        }

        StoreHeading {
            visible: sheetColumn.features.length > 0
            text: qsTr("ce qu’il sait faire")
        }
        Repeater {
            model: sheetColumn.features

            delegate: Item {
                id: feature

                required property string modelData

                width: sheetColumn.width
                height: Math.max(40, featureText.implicitHeight + 18)

                Text {
                    id: featureText

                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    text: feature.modelData
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(15)
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: Theme.lineColor
                }
            }
        }

        Text {
            visible: !!sheetView.app.developer
            topPadding: 26
            textFormat: Text.PlainText
            text: qsTr("par %1").arg(sheetView.app.developer ?? "")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }
    }
}
