pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// L'image est une graine : on la dépose dans la clé, puis on la fait pousser
NScene {
    id: view

    required property var client
    required property var session

    signal browse()

    // La clé où la graine est déposée
    property string planted: ""
    readonly property var targets: session.targets
    readonly property var chosen: targets.find(t => t.path === planted) ?? null
    readonly property bool working: session.running

    help: session.state !== "idle" && session.message !== "" ? session.message
        : !targets.length ? qsTr("Branche une clé USB : elle apparaît ici toute seule.")
        : !session.hasImage ? qsTr("Choisis une image : elle deviendra la graine.")
        : planted === "" ? qsTr("Glisse la graine dans la clé.")
        : qsTr("Maintiens « planter » : tout ce que la clé contient sera effacé.")
    placeholder: qsTr("« choisir une image », ou le chemin d’une ISO")
    chips: working ? [] : [qsTr("choisir une image…")]

    onTargetsChanged: if (!chosen) planted = ""
    onAsked: phrase => {
        if (phrase.startsWith("/") || phrase.startsWith("file:"))
            session.chooseImage(phrase)
        else
            browse()
    }

    // La graine
    NOrb {
        id: seed

        readonly property real homeX: view.stageItem.width * 0.2
        property real px: -1
        property real py: -1

        visible: view.session.hasImage && view.planted === ""
        cx: px >= 0 ? px : homeX
        cy: py >= 0 ? py : view.cy + Math.sin(view.t * 2) * 4
        radius: 34
        hue: -0.25
        strength: 0.7
        z: 3

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: view.session.image.name ?? ""
        Keys.onReturnPressed: if (view.targets.length) view.planted = view.targets[0].path

        Text {
            anchors { top: parent.bottom; topMargin: 6; horizontalCenter: parent.horizontalCenter }
            width: Math.min(implicitWidth, 220)
            elide: Text.ElideMiddle
            textFormat: Text.PlainText
            text: view.session.hasImage ? view.session.image.name + " · " + view.client.formatSize(view.session.image.size) : ""
            color: Theme.textColor
            font.pixelSize: 12
        }

        MouseArea {
            property point from

            anchors.fill: parent
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
            onPressed: mouse => {
                from = mapToItem(view.stageItem, mouse.x, mouse.y)
                seed.px = seed.cx
                seed.py = seed.cy
            }
            onPositionChanged: mouse => {
                const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                seed.px += at.x - from.x
                seed.py += at.y - from.y
                from = at
            }
            onReleased: {
                for (let i = 0; i < keys.count; ++i) {
                    const key = keys.itemAt(i)
                    const centre = key.mapToItem(view.stageItem, key.width / 2, key.height / 2)
                    if (key.fits && Math.hypot(seed.px - centre.x, seed.py - centre.y) < 90)
                        view.planted = key.modelData.path
                }
                seed.px = seed.py = -1
            }
        }
    }

    // Les clés
    Row {
        anchors { verticalCenter: parent.verticalCenter; right: parent.right; rightMargin: view.stageItem.width * 0.16 }
        spacing: 30

        Repeater {
            id: keys

            model: view.targets.slice(0, 3)

            delegate: Item {
                id: key

                required property var modelData
                readonly property bool fits: !view.session.hasImage || view.session.fits(modelData.path)
                readonly property bool here: view.planted === modelData.path

                width: 110
                height: 210
                opacity: fits ? 1 : 0.4

                Rectangle {
                    x: 33
                    y: 6
                    width: 44
                    height: 28
                    radius: 6
                    color: Theme.withAlpha(Theme.accentColor, 0.2)
                    border.color: Theme.outlineColor
                }
                Rectangle {
                    id: body

                    x: 9
                    y: 32
                    width: 92
                    height: 134
                    radius: 30
                    color: Theme.veilColor
                    border.width: key.here ? 2 : 1
                    border.color: Theme.accentColor

                    // La sève monte avec l'écriture
                    Rectangle {
                        anchors { bottom: parent.bottom; left: parent.left; right: parent.right; margins: 8 }
                        visible: key.here
                        height: Math.max(20, (parent.height - 16) * (view.session.state === "done" ? 1
                            : view.working ? view.session.progress : 0.15))
                        radius: 20
                        color: Theme.hue(0.6, -0.25)
                    }
                    Text {
                        anchors.centerIn: parent
                        text: !key.here ? "" : view.session.state === "done" ? "✓"
                            : view.working ? Math.round(view.session.progress * 100) + " %" : "✦"
                        color: Theme.textColor
                        font.pixelSize: 22
                    }
                }
                Text {
                    y: 174
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: (key.modelData.name || qsTr("Clé USB")) + "\n" + view.client.formatSize(key.modelData.size)
                        + (key.fits ? "" : "\n" + qsTr("trop petite"))
                    color: Theme.textColor
                    font.pixelSize: 11
                }
            }
        }
    }

    Column {
        anchors { horizontalCenter: parent.horizontalCenter; verticalCenter: parent.verticalCenter }
        spacing: 10

        NHold {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: view.chosen !== null && view.session.hasImage && view.session.state === "idle"
            width: 110
            height: 110
            duration: 2000
            text: qsTr("planter")
            // Relu après écriture, comme dans la vue classique
            onHeld: view.session.write(view.planted, true)
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: view.planted !== "" && view.session.state === "idle"
            text: qsTr("reprendre la graine")
            onClicked: view.planted = ""
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: view.working
            text: qsTr("annuler")
            onClicked: view.session.cancel()
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: view.session.state === "done" && view.chosen !== null
            text: qsTr("éjecter la clé")
            onClicked: view.session.eject()
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: view.session.state === "done" || view.session.state === "failed"
            text: "OK"
            onClicked: {
                view.session.reset()
                view.planted = ""
            }
        }
    }
}
