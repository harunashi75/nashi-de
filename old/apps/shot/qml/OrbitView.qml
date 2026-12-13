pragma ComponentBehavior: Bound

import QtQuick
import NashiKit
import NashiShot

// Pas de rectangle ni de boîte « Enregistrer sous » : on entoure ce qu'on veut
// garder, puis on lance le morceau vers sa destination
NScene {
    id: view

    required property ShotDocument document
    property bool busy: false
    property string status: ""
    // La capture désignait déjà un morceau (fenêtre, zone)
    property bool grabbed: false

    signal captureRequested(int mode, int delay)
    signal saveRequested()
    signal saveAsRequested()
    signal copyRequested()

    // Le morceau est détaché : on le déplace au lieu d'entourer
    property bool held: false

    help: document.empty ? qsTr("Capture l’écran : entoure ensuite ce que tu veux garder, et lance-le vers une destination.")
        : held ? qsTr("Lance-le vers une destination.")
        : qsTr("Entoure ce que tu veux garder. Il se détache et flotte.")
    placeholder: qsTr("« capture tout l’écran », « dans 5 s »")
    chips: document.empty ? [qsTr("tout l’écran"), qsTr("une fenêtre"), qsTr("une zone")]
        : held ? [qsTr("recommencer"), qsTr("nouvelle capture")]
        : [qsTr("tout garder"), qsTr("nouvelle capture")]

    // La taille en pixels est déjà écrite sous le morceau
    onStatusChanged: if (status !== "" && !/px$/.test(status)) say(status)

    Connections {
        target: view.document
        function onImageChanged() {
            view.held = view.document.canUndo || view.grabbed
        }
    }

    onAsked: phrase => {
        const delay = phrase.match(/(\d+)\s*s\b/)
        if (phrase === qsTr("tout garder")) {
            held = true
        } else if (phrase === qsTr("recommencer")) {
            if (document.canUndo)
                document.undo()
            held = false
        } else if (phrase === qsTr("nouvelle capture")) {
            captureRequested(0, 0)
        } else if (/fen[êe]tre|window/i.test(phrase)) {
            captureRequested(3, 0)
        } else if (/zone|region|area/i.test(phrase)) {
            captureRequested(4, 0)
        } else if (/copi|copy/i.test(phrase) && !document.empty) {
            copyRequested()
        } else if (/enregistr|save/i.test(phrase) && !document.empty) {
            saveRequested()
        } else {
            captureRequested(0, delay ? Math.min(60, Number(delay[1])) * 1000 : 0)
        }
    }

    NOrb {
        cx: view.cx
        cy: view.cy
        radius: 56
        visible: view.document.empty
        strength: 0.3

        Text {
            anchors.centerIn: parent
            text: qsTr("capturer")
            color: Theme.textColor
            font.pixelSize: 14
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            enabled: !view.busy
            onClicked: view.captureRequested(0, 0)
        }
    }

    // Les destinations
    component Target: Item {
        id: target

        property string label
        property real hue: 0
        signal chosen()

        function catches(x, y) {
            return visible && Math.hypot(x - (this.x + width / 2), y - (this.y + 26)) < 80
        }

        width: 110
        height: 80
        visible: !view.document.empty
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: label
        Keys.onReturnPressed: chosen()

        NOrb {
            cx: parent.width / 2
            cy: 26
            radius: 19
            hue: target.hue
            strength: 0.6
        }
        Text {
            y: 52
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: target.label
            color: Theme.textColor
            font.pixelSize: 12
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: target.chosen()
        }
    }

    Target {
        id: toClipboard

        x: 0
        y: view.cy - 40
        hue: -0.17
        label: qsTr("presse-papiers")
        onChosen: view.copyRequested()
    }
    Target {
        id: toPictures

        x: view.stageItem.width - width
        y: view.cy - 90
        hue: 0.11
        label: qsTr("Images")
        onChosen: view.saveRequested()
    }
    Target {
        id: toElsewhere

        x: view.stageItem.width - width
        y: view.cy + 10
        hue: 0.27
        label: qsTr("ailleurs…")
        onChosen: view.saveAsRequested()
    }

    Item {
        id: piece

        readonly property real room: view.stageItem.width - 260
        readonly property real factor: view.document.empty ? 1 : Math.min(1, room / view.document.imageWidth,
            (view.stageItem.height - 30) / view.document.imageHeight) * (view.held ? 0.8 : 1)
        property real dx: 0
        property real dy: 0

        visible: !view.document.empty
        width: view.document.imageWidth * factor
        height: view.document.imageHeight * factor
        x: view.cx - width / 2 + dx
        y: view.cy - height / 2 + dy + (view.held && !grip.pressed ? Math.sin(view.t * 2) * 4 : 0)

        ShotView {
            anchors.fill: parent
            image: view.document.image
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            radius: 6
            color: "transparent"
            border.width: view.held ? 2 : 1
            border.color: view.held ? Theme.textColor : Theme.hue(0.5)
        }
        Text {
            anchors { top: parent.bottom; topMargin: 6; horizontalCenter: parent.horizontalCenter }
            text: view.document.imageWidth + " × " + view.document.imageHeight
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
        }

        // Le trait qu'on trace autour
        Canvas {
            id: lasso

            property var trail: []

            anchors.fill: parent
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                if (trail.length < 2)
                    return
                ctx.strokeStyle = Theme.textColor
                ctx.lineWidth = 2.5
                ctx.beginPath()
                ctx.moveTo(trail[0].x, trail[0].y)
                for (const p of trail)
                    ctx.lineTo(p.x, p.y)
                ctx.stroke()
            }
        }

        MouseArea {
            id: grip

            property point from

            anchors.fill: parent
            cursorShape: view.held ? (pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor) : Qt.CrossCursor
            onPressed: mouse => {
                from = mapToItem(view.stageItem, mouse.x, mouse.y)
                lasso.trail = view.held ? [] : [Qt.point(mouse.x, mouse.y)]
            }
            onPositionChanged: mouse => {
                if (view.held) {
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    piece.dx += at.x - from.x
                    piece.dy += at.y - from.y
                    from = at
                } else {
                    lasso.trail.push(Qt.point(Math.max(0, Math.min(width, mouse.x)), Math.max(0, Math.min(height, mouse.y))))
                    lasso.requestPaint()
                }
            }
            onReleased: mouse => {
                if (view.held) {
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    for (const target of [toClipboard, toPictures, toElsewhere])
                        if (target.catches(at.x, at.y))
                            target.chosen()
                    piece.dx = piece.dy = 0
                    return
                }
                const xs = lasso.trail.map(p => p.x), ys = lasso.trail.map(p => p.y)
                lasso.trail = []
                lasso.requestPaint()
                const left = Math.min(...xs), top = Math.min(...ys)
                const w = Math.max(...xs) - left, h = Math.max(...ys) - top
                // Un simple clic ne change rien
                if (w < 24 || h < 24)
                    return
                const k = piece.factor
                view.document.crop(Math.round(left / k), Math.round(top / k), Math.round(w / k), Math.round(h / k))
            }
        }
    }
}
