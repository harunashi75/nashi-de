pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects
import QtMultimedia
import NashiKit

// Aucun bouton : on touche le centre, on tourne l'anneau, et la suite gravite
// autour comme des lunes.
NScene {
    id: view

    required property var host
    required property var mediaPlayer
    property real volume: 1
    property url coverUrl

    readonly property real ringRadius: Math.max(70, Math.min(stageItem.width * 0.24, stageItem.height / 2 - 34, 170))
    readonly property real progress: mediaPlayer.duration > 0 ? mediaPlayer.position / mediaPlayer.duration : 0
    // Les cinq suivants de la liste
    readonly property var next: {
        const list = []
        for (let i = 1; i <= Math.min(5, host.playlist.length - 1); ++i)
            list.push((host.current + i) % host.playlist.length)
        return list
    }

    help: host.hasMedia
        ? qsTr("Touche le centre pour lire ou mettre en pause, tourne l’anneau pour avancer, glisse au centre vers le haut ou le bas pour le volume.")
        : qsTr("Touche le centre pour choisir un média, ou dépose-le ici.")
    placeholder: qsTr("« suivant », « pause », ou le nom d’un titre")
    chips: host.hasMedia ? [qsTr("ajouter…")] : []

    onAsked: phrase => {
        const word = phrase.toLocaleLowerCase()
        if (phrase === qsTr("ajouter…") || /^(ouvr|open|ajout|add)/.test(word))
            host.openDialog()
        else if (/^(suivant|next)/.test(word))
            host.skip(1)
        else if (/^(pr[ée]c[ée]dent|previous)/.test(word))
            host.skip(-1)
        else if (/^(pause|lecture|play|stop)/.test(word))
            host.togglePlay()
        else if (/^(plus fort|louder)/.test(word))
            host.setVolume(volume + 0.15)
        else if (/^(moins fort|quieter)/.test(word))
            host.setVolume(volume - 0.15)
        else {
            const index = host.playlist.findIndex(url => host.itemTitle(url).toLocaleLowerCase().includes(word))
            if (index >= 0)
                host.playAt(index)
            else
                say(qsTr("Rien de ce nom dans la liste."))
        }
    }
    onProgressChanged: ring.requestPaint()
    onVolumeChanged: ring.requestPaint()
    onTChanged: if (host.playing) ring.requestPaint()
    onVisibleChanged: if (visible) ring.requestPaint()

    Canvas {
        id: ring

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const x = view.cx, y = view.cy, r = view.ringRadius
            // Le souffle de la musique
            ctx.lineWidth = 2
            for (let i = 0; i < 72; ++i) {
                const a = i / 72 * 2 * Math.PI
                const beat = view.host.playing
                    ? Math.abs(Math.sin(view.t * 3 + i * 0.7) * Math.sin(view.t * 1.7 + i * 0.23)) : 0.1
                const long = beat * view.volume * 30 + 3
                ctx.strokeStyle = Theme.hue(0.45, i / 400)
                ctx.beginPath()
                ctx.moveTo(x + Math.cos(a) * (r + 14), y + Math.sin(a) * (r + 14))
                ctx.lineTo(x + Math.cos(a) * (r + 14 + long), y + Math.sin(a) * (r + 14 + long))
                ctx.stroke()
            }
            ctx.lineWidth = 6
            ctx.strokeStyle = Theme.hue(0.2, 0)
            ctx.beginPath()
            ctx.arc(x, y, r, 0, 2 * Math.PI)
            ctx.stroke()
            if (view.progress > 0) {
                const end = view.progress * 2 * Math.PI - Math.PI / 2
                ctx.strokeStyle = Theme.hue(1, 0)
                ctx.beginPath()
                ctx.arc(x, y, r, -Math.PI / 2, end)
                ctx.stroke()
                ctx.fillStyle = Theme.textColor
                ctx.beginPath()
                ctx.arc(x + Math.cos(end) * r, y + Math.sin(end) * r, 9, 0, 2 * Math.PI)
                ctx.fill()
            }
        }
    }

    MouseArea {
        anchors.fill: parent

        property string part
        property point from
        property bool moved: false

        function seek(mouse) {
            const turn = (Math.atan2(mouse.y - view.cy, mouse.x - view.cx) / (2 * Math.PI) + 1.25) % 1
            view.host.seekTo(turn * view.mediaPlayer.duration)
        }

        onPressed: mouse => {
            const d = Math.hypot(mouse.x - view.cx, mouse.y - view.cy)
            part = Math.abs(d - view.ringRadius) < 22 && view.host.hasMedia ? "ring"
                : d < view.ringRadius * 0.85 ? "heart" : ""
            from = Qt.point(mouse.x, mouse.y)
            moved = false
            if (part === "ring")
                seek(mouse)
        }
        onPositionChanged: mouse => {
            if (part === "ring") {
                seek(mouse)
            } else if (part === "heart" && (moved || Math.abs(mouse.y - from.y) > 8)) {
                moved = true
                view.host.setVolume(view.volume - (mouse.y - from.y) / 200)
                from = Qt.point(mouse.x, mouse.y)
            }
        }
        onReleased: if (part === "heart" && !moved) view.host.togglePlay()
        onWheel: wheel => view.host.setVolume(view.volume + (wheel.angleDelta.y > 0 ? 0.05 : -0.05))
    }

    // La pochette au cœur de l'anneau
    Item {
        x: view.cx - width / 2
        y: view.cy - height / 2
        width: view.ringRadius * 1.6
        height: width

        NOrb {
            cx: parent.width / 2
            cy: parent.height / 2
            radius: parent.width / 2
            strength: 0.14
        }
        Image {
            id: cover

            anchors.fill: parent
            source: view.coverUrl
            fillMode: Image.PreserveAspectCrop
            visible: false
        }
        Rectangle {
            id: round

            anchors.fill: parent
            radius: width / 2
            visible: false
            layer.enabled: true
        }
        MultiEffect {
            anchors.fill: parent
            visible: cover.status === Image.Ready
            source: cover
            maskEnabled: true
            maskSource: round
            brightness: -0.35
        }

        Column {
            anchors.centerIn: parent
            width: parent.width - 30
            spacing: 6

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: view.host.hasMedia ? view.host.trackTitle : qsTr("Choisir")
                color: cover.status === Image.Ready ? "#ffffff" : Theme.textColor
                font.pixelSize: 20
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                visible: text !== ""
                text: view.host.notice !== "" ? view.host.notice : view.host.artist
                color: cover.status === Image.Ready ? "#dddddd" : Theme.mutedTextColor
                font.pixelSize: 12
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                visible: view.host.hasMedia
                text: (view.host.playing ? "" : "❚❚  ") + view.host.format(view.mediaPlayer.position)
                    + " / " + view.host.format(view.mediaPlayer.duration)
                color: cover.status === Image.Ready ? "#dddddd" : Theme.mutedTextColor
                font.pixelSize: 12
            }
        }
    }

    Repeater {
        model: view.next

        delegate: Item {
            id: moon

            required property int modelData
            required property int index

            x: view.cx + view.ringRadius + 76
            y: view.cy + (index - (view.next.length - 1) / 2) * 46 - 18
            width: Math.max(0, view.stageItem.width - x - 8)
            height: 36
            visible: width > 90

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: title.text
            Keys.onReturnPressed: view.host.playAt(modelData)

            NOrb {
                cx: 18
                cy: 18
                radius: 15 - moon.index * 1.6
                hue: (moon.modelData % 6) * 0.07 - 0.18
                strength: touch.containsMouse ? 0.9 : 0.55
            }
            Text {
                id: title

                x: 44
                width: parent.width - 44
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: view.host.itemTitle(view.host.playlist[moon.modelData] ?? "")
                color: Theme.textColor
                font.pixelSize: 12
            }
            MouseArea {
                id: touch
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: view.host.playAt(moon.modelData)
            }
        }
    }
}
