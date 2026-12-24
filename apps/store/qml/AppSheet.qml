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

        readonly property var other: {
            const sources = sheetView.app.sources ?? []
            return sources.find(s => s.id !== sheetView.app.source)
        }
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
            font.pixelSize: Theme.fontBody + 1
        }
        Text {
            width: parent.width
            topPadding: 2
            bottomPadding: 24
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: [sheetView.app.sourceLabel,
                   sheetView.app.version ? qsTr("version %1").arg(sheetView.app.version) : "",
                   sheetView.app.size, sheetView.app.license,
                   sheetView.app.verified && sheetView.app.source === "flathub" ? qsTr("éditeur vérifié") : ""]
                .filter(x => !!x).join(" · ")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall + 1
        }

        // Les verbes de la fiche, ou la jauge
        Row {
            visible: !sheetView.app.busy
            spacing: 22
            bottomPadding: 8

            Repeater {
                model: sheetView.app.busy ? [] : sheetView.verbs.filter(v => v.act !== "see")

                delegate: AbstractButton {
                    id: sheetVerb

                    required property var modelData
                    required property int index

                    padding: 0
                    focusPolicy: Qt.NoFocus
                    Accessible.name: modelData.label
                    onClicked: sheetView.acted(modelData.act, "")

                    contentItem: Text {
                        text: sheetVerb.modelData.label
                        color: sheetVerb.index === 0 || sheetVerb.hovered ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.fontBody + 2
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
                font.pixelSize: Theme.fontSmall + 1
            }
        }
        Column {
            visible: !!sheetView.app.busy
            spacing: 8
            bottomPadding: 8

            Text {
                text: sheetView.app.busy ? sheetView.info : ""
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall + 1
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

        // L'autre source, pour qui la préfère
        Row {
            visible: !!sheetColumn.other && !sheetView.app.installed && !sheetView.app.busy
            topPadding: 6
            spacing: 14

            Text {
                textFormat: Text.PlainText
                text: sheetColumn.other
                    ? [qsTr("Aussi sur %1").arg(sheetColumn.other.label), sheetColumn.other.version, sheetColumn.other.size]
                        .filter(x => !!x).join(" · ")
                    : ""
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall + 1
            }
            Text {
                text: sheetColumn.other ? qsTr("installe depuis %1").arg(sheetColumn.other.label) : ""
                color: otherHover.hovered ? Theme.textColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall + 1

                HoverHandler {
                    id: otherHover
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    onTapped: sheetView.acted("install", sheetColumn.other.id)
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
            font.pixelSize: Theme.fontSmall + 1
        }
        Row {
            visible: !!sheetView.app.aur
            width: parent.width
            spacing: 8
            bottomPadding: 18

            Text {
                width: Math.min(implicitWidth, parent.width - recipeVerb.width - 8)
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                text: sheetView.app.warning ?? ""
                color: Theme.warmColor
                font.pixelSize: 15
                font.weight: Font.Light
            }
            AbstractButton {
                id: recipeVerb

                padding: 0
                focusPolicy: Qt.NoFocus
                Accessible.name: recipeLabel.text
                onClicked: sheetView.recipeToggled()

                contentItem: Text {
                    id: recipeLabel

                    text: sheetView.recipeShown ? qsTr("cache la recette") : qsTr("lis la recette")
                    color: Theme.warmColor
                    font.pixelSize: 15
                    font.weight: Font.Light
                }
                background: Rectangle {
                    y: parent.height + 2
                    height: 1
                    width: parent.width
                    color: Theme.warmColor
                    opacity: recipeVerb.hovered ? 0.9 : 0.4
                }
            }
        }
        RecipeReview {
            visible: !!sheetView.app.review
            width: parent.width
            known: !!sheetView.app.recipeKnown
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
                font.pixelSize: 13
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
                font.pixelSize: 16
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
                    font.pixelSize: Theme.fontBody + 1
                }
                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: permission.modelData.reach
                    color: permission.modelData.wide ? Theme.warmColor
                        : permission.modelData.none ? Theme.subtleTextColor : Theme.textColor
                    font.pixelSize: Theme.fontBody + 1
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
                    font.pixelSize: Theme.fontBody + 1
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
            font.pixelSize: Theme.fontSmall + 1
        }
    }
}
