pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Les verbes de « ça », posés près de la chose (design/calme/apps.html,
// #verbs) : quelques mots pâles sur le papier, l'encre au survol. Aucun
// menu : on clique la phrase ou l'image, on choisit un mot, ils s'effacent.
Rectangle {
    id: verbs

    property var words: []
    readonly property bool shown: state === "on"

    signal chosen(string word)

    // Près du point (x, y) de « parent », sans sortir de la surface
    function showAt(x, y) {
        verbs.x = Math.max(8, Math.min(parent.width - width - 8, x))
        verbs.y = Math.max(8, Math.min(parent.height - height - 8, y))
        state = "on"
    }

    function hide() {
        state = ""
    }

    z: 10
    width: row.implicitWidth + 20
    height: row.implicitHeight + 8
    radius: Theme.radiusSmall
    color: Theme.panelColor
    border.color: Theme.lineColor
    opacity: 0
    visible: opacity > 0
    transform: Translate { id: shift; y: -4 }

    states: State {
        name: "on"
        PropertyChanges { verbs.opacity: 1 }
        PropertyChanges { shift.y: 0 }
    }
    transitions: Transition {
        NumberAnimation { properties: "opacity,y"; duration: Theme.motionNormal; easing.type: Easing.OutCubic }
    }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 16

        Repeater {
            model: verbs.words

            delegate: AbstractButton {
                id: word

                required property string modelData

                padding: 0
                focusPolicy: Qt.NoFocus
                Accessible.name: modelData
                onClicked: {
                    verbs.hide()
                    verbs.chosen(modelData)
                }

                contentItem: Text {
                    text: word.modelData
                    color: word.hovered ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall + 1

                    Behavior on color {
                        ColorAnimation { duration: Theme.motionFast }
                    }
                }
                background: null
            }
        }
    }

    Shortcut {
        sequence: "Escape"
        enabled: verbs.shown
        onActivated: verbs.hide()
    }
}
