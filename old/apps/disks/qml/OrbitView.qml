pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Chaque disque est une planète, ses volumes des anneaux qu'on voit se remplir
NScene {
    id: view

    required property var client
    property string selected: ""
    property string message: ""

    signal select(string path)
    signal volumeAction(string action, var volume)
    signal driveAction(string action)

    readonly property var drives: client.drives
    readonly property var drive: drives.find(d => d.path === selected) ?? null
    readonly property var volumes: drive ? drive.volumes.slice(0, 6) : []
    property int ring: 0
    readonly property var volume: volumes[Math.min(ring, volumes.length - 1)] ?? null

    help: client.busy ? client.busyText
        : qsTr("Chaque disque est une planète, ses volumes des anneaux. Touche un volume pour voir ce qu’on peut en faire.")
    placeholder: qsTr("« qu’est-ce qui prend de la place ? »")

    onSelectedChanged: ring = 0
    onMessageChanged: if (message !== "") say(message)
    onVolumesChanged: arcs.requestPaint()
    onRingChanged: arcs.requestPaint()

    onAsked: phrase => {
        if (/sant|health/i.test(phrase) && drive) {
            const smart = drive.smart
            say(smart.available ? (smart.failing ? qsTr("Ce disque signale une panne : sauvegarde-le.")
                    : qsTr("En bonne santé, %1 °C.").arg(smart.temperature))
                : qsTr("Ce disque ne dit rien de sa santé."))
            return
        }
        let best = null
        for (const d of drives)
            for (const v of d.volumes)
                if (v.used > 0 && (!best || v.used > best.volume.used))
                    best = { drive: d, volume: v }
        say(best ? qsTr("Surtout « %1 » sur %2 : %3 occupés.")
                .arg(label(best.volume)).arg(best.drive.name).arg(client.formatSize(best.volume.used))
            : qsTr("Je ne vois pas de volume monté."))
    }

    function label(v) {
        return v.free ? qsTr("libre") : v.label || v.name || v.fs || v.device
    }
    function fill(v) {
        return v.free || !(v.total > 0) ? 0 : v.used / v.total
    }
    readonly property real outer: Math.max(90, Math.min(stageItem.height / 2 - 34, stageItem.width / 2 - 140, 220))
    readonly property real step: (outer - 48) / Math.max(3, volumes.length)
    function ringRadius(i) {
        return 48 + step * (i + 0.4)
    }

    Canvas {
        id: arcs

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const x = view.cx, y = view.cy - 14
            view.volumes.forEach((v, i) => {
                const r = view.ringRadius(i)
                const on = i === Math.min(view.ring, view.volumes.length - 1)
                ctx.lineWidth = view.step * 0.7
                ctx.strokeStyle = Theme.hue(v.free ? 0.05 : on ? 0.26 : 0.14, i * 0.09 - 0.1)
                ctx.beginPath()
                ctx.arc(x, y, r, 0, 2 * Math.PI)
                ctx.stroke()
                const full = view.fill(v)
                if (full > 0) {
                    ctx.strokeStyle = Theme.hue(on ? 1 : 0.6, i * 0.09 - 0.1)
                    ctx.beginPath()
                    ctx.arc(x, y, r, -Math.PI / 2, -Math.PI / 2 + full * 2 * Math.PI)
                    ctx.stroke()
                }
            })
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: mouse => {
            const d = Math.hypot(mouse.x - view.cx, mouse.y - view.cy + 14)
            const i = Math.round((d - view.ringRadius(0)) / view.step)
            if (i >= 0 && i < view.volumes.length)
                view.ring = i
        }
    }

    NOrb {
        cx: view.cx
        cy: view.cy - 14
        radius: 40
        strength: 0.3

        Column {
            anchors.centerIn: parent
            width: 74

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: view.drive ? view.drive.name || view.drive.device : ""
                color: Theme.textColor
                font.pixelSize: 11
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: view.drive ? view.client.formatSize(view.drive.size) : ""
                color: Theme.mutedTextColor
                font.pixelSize: 10
            }
        }
    }

    // Les autres mondes
    Column {
        anchors { left: parent.left; verticalCenter: parent.verticalCenter }
        width: 120
        spacing: 8

        Repeater {
            model: view.drives

            delegate: Item {
                id: world

                required property var modelData
                required property int index

                width: parent.width
                height: 62
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: name.text
                Keys.onReturnPressed: view.select(modelData.path)

                NOrb {
                    cx: parent.width / 2
                    cy: 22
                    radius: 17
                    hue: (world.index % 5) * 0.09 - 0.15
                    selected: world.modelData.path === view.selected
                }
                Text {
                    id: name

                    y: 42
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: world.modelData.name || world.modelData.device
                    color: Theme.textColor
                    font.pixelSize: 11
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: view.select(world.modelData.path)
                }
            }
        }
    }

    // Les volumes, et ce qu'on peut faire de celui qu'on regarde
    Column {
        id: side

        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        width: 150
        spacing: 6
        z: 2

        Repeater {
            model: view.volumes

            delegate: NPill {
                required property var modelData
                required property int index

                width: side.width
                implicitHeight: 28
                selected: index === Math.min(view.ring, view.volumes.length - 1)
                text: view.label(modelData).slice(0, 12) + " · " + view.client.formatSize(modelData.size)
                onClicked: view.ring = index
            }
        }
    }

    Flow {
        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
        width: Math.min(implicitWidth, parent.width)
        spacing: 6
        z: 3

        component Act: NPill {
            property string verb
            property bool whole: false

            implicitHeight: 28
            enabled: !view.client.busy
            onClicked: whole ? view.driveAction(verb) : view.volumeAction(verb, view.volume)
        }

        readonly property var v: view.volume

        Act { visible: !!parent.v && !parent.v.free && parent.v.hasFilesystem && !parent.v.mounted; verb: "mount"; text: qsTr("monter") }
        Act { visible: !!parent.v && !!parent.v.mounted; verb: "open"; text: qsTr("ouvrir") }
        Act { visible: !!parent.v && !!parent.v.mounted && !parent.v.system; verb: "unmount"; text: qsTr("démonter") }
        Act { visible: !!parent.v && !parent.v.free && parent.v.hasFilesystem && !parent.v.system; verb: "check"; text: qsTr("vérifier") }
        Act { visible: !!parent.v && !parent.v.free && !parent.v.system; verb: "format"; text: qsTr("formater…") }
        Act { visible: !!parent.v && !!parent.v.free; verb: "create"; text: qsTr("créer un volume…") }
        Act { visible: !!view.drive && view.drive.ejectable && !view.drive.system; whole: true; verb: "eject"; text: qsTr("éjecter") }
    }
}
