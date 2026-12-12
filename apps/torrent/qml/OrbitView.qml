pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Plus de barres de progression : chaque transfert est une comète qui
// s'approche. Sa distance, c'est ce qu'il reste.
NScene {
    id: view

    required property var session
    property string problem: ""

    signal add(string source)
    signal browse()
    signal removeRequested(int id, string name)

    help: session.count
        ? qsTr("La distance, c’est ce qu’il reste. Touche une comète pour la geler, lance-la dans le trou noir pour la retirer.")
        : qsTr("Aucun transfert. Colle un lien magnet, ou dépose un fichier .torrent.")
    placeholder: qsTr("Colle un lien magnet, ou « tout en pause »")
    chips: [qsTr("ouvrir un torrent…")].concat(session.count ? [qsTr("tout en pause"), qsTr("reprendre")] : [])

    onProblemChanged: if (problem !== "") say(problem)
    onAsked: phrase => {
        if (phrase === qsTr("ouvrir un torrent…"))
            browse()
        else if (phrase === qsTr("tout en pause") || phrase === "pause")
            session.pauseAll()
        else if (phrase === qsTr("reprendre"))
            session.resumeAll()
        else
            add(phrase)
    }

    NOrb {
        cx: view.cx
        cy: view.cy
        radius: 24
        strength: 0.45

        Text {
            anchors.centerIn: parent
            text: qsTr("toi")
            color: Theme.textColor
            font.pixelSize: 12
        }
    }
    Text {
        x: view.cx - width / 2
        y: view.cy + 30
        visible: view.session.count > 0
        text: "↓ " + view.session.formatSize(view.session.downloadRate) + "/s   ↑ "
            + view.session.formatSize(view.session.uploadRate) + "/s"
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontCaption
    }

    NHole {
        id: hole

        cx: view.stageItem.width - 40
        cy: view.stageItem.height - 40
        visible: view.session.count > 0
    }

    Repeater {
        model: view.session

        delegate: Item {
            id: comet

            required property int index
            required property int torrentId
            required property string name
            required property string status
            required property bool paused
            required property bool finished
            required property real progress
            required property real size
            required property real downRate
            required property string error

            // Réparties autour, chacune sur son rayon
            readonly property real angle: index / Math.max(1, view.session.count) * 2 * Math.PI - 2.4
            readonly property real away: 0.22 + (1 - Math.max(0, Math.min(1, progress))) * 0.78
            readonly property real homeX: view.cx + Math.cos(angle) * away * Math.max(100, view.stageItem.width / 2 - 90)
            readonly property real homeY: view.cy + Math.sin(angle) * away * Math.max(70, view.stageItem.height / 2 - 56)
            property real px: -1
            property real py: -1

            x: px >= 0 ? px : homeX
            y: py >= 0 ? py : homeY
            z: grip.pressed ? 2 : 1

            // La traîne, vers là d'où elle vient
            Repeater {
                model: comet.paused || comet.finished ? 0 : 12

                delegate: Rectangle {
                    required property int index

                    readonly property real far: 14 + index * 8

                    x: Math.cos(comet.angle) * far - width / 2
                    y: Math.sin(comet.angle) * far - height / 2 + Math.sin(view.t * 5 + index) * 1.5
                    width: 11 - index * 0.7
                    height: width
                    radius: width / 2
                    color: orb.tone
                    opacity: 0.4 - index * 0.03
                }
            }

            NOrb {
                id: orb

                radius: 17
                hue: comet.status === "error" ? 0.3 : (comet.torrentId % 6) * 0.08 - 0.2
                strength: comet.paused ? 0.15 : comet.finished ? 0.9 : 0.6
                selected: grip.pressed

                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: comet.name
                Keys.onReturnPressed: view.session.setPaused(comet.torrentId, !comet.paused)
                Keys.onDeletePressed: view.removeRequested(comet.torrentId, comet.name)

                Text {
                    anchors.centerIn: parent
                    text: comet.finished ? "✓" : comet.paused ? "❚❚" : ""
                    color: Theme.textColor
                    font.pixelSize: 12
                }

                MouseArea {
                    id: grip

                    property point from
                    property bool moved: false

                    anchors.fill: parent
                    anchors.margins: -5
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: Qt.PointingHandCursor
                    onPressed: mouse => {
                        from = mapToItem(view.stageItem, mouse.x, mouse.y)
                        moved = false
                    }
                    onPositionChanged: mouse => {
                        const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                        if (!moved && Math.hypot(at.x - from.x, at.y - from.y) < 8)
                            return
                        if (!moved) {
                            comet.px = comet.x
                            comet.py = comet.y
                            moved = true
                        }
                        comet.px += at.x - from.x
                        comet.py += at.y - from.y
                        from = at
                    }
                    onReleased: mouse => {
                        if (mouse.button === Qt.RightButton)
                            view.session.openFolder(comet.torrentId)
                        else if (!moved)
                            view.session.setPaused(comet.torrentId, !comet.paused)
                        else if (hole.swallows(comet.px, comet.py, 14))
                            view.removeRequested(comet.torrentId, comet.name)
                        comet.px = comet.py = -1
                    }
                }
            }

            Column {
                x: -width / 2
                y: 20
                width: 150

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideMiddle
                    textFormat: Text.PlainText
                    text: comet.name
                    color: Theme.textColor
                    font.pixelSize: 12
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: comet.status === "error" ? comet.error
                        : comet.finished ? qsTr("arrivé")
                        : comet.status === "metadata" ? qsTr("je cherche…")
                        : comet.paused ? qsTr("gelé · %1 %").arg(Math.floor(comet.progress * 100))
                        : qsTr("%1 % · %2/s").arg(Math.floor(comet.progress * 100)).arg(view.session.formatSize(comet.downRate))
                    color: comet.status === "error" ? Theme.dangerColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontCaption
                }
            }
        }
    }
}
