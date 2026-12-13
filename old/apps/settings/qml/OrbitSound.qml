pragma ComponentBehavior: Bound

import QtQuick

import NashiKit
import NashiSettings

// Son : une onde qu'on étire ; les sorties gravitent autour
OrbitScene {
    id: scene

    readonly property var output: AudioSettings.output
    readonly property var devices: output.devices || []
    readonly property var current: devices.find(entry => entry.id === output.activeDevice)
    readonly property bool muted: !!output.muted
    property real draft: -1
    readonly property real level: draft >= 0 ? draft : Math.min(100, output.volume || 0) / 100

    name: qsTr("Son")
    page: "sound"
    help: qsTr("Étire l’onde pour monter le son, resserre-la pour le baisser. Touche le cœur pour le silence, ou une sortie pour y envoyer le son.")
    status: !AudioSettings.available ? qsTr("Indisponible")
        : muted ? qsTr("Silence") : Math.round(level * 100) + " %"

    onLevelChanged: repaint()

    function commit(value) {
        AudioSettings.setVolume(false, Math.round(value * 100))
        if (muted)
            AudioSettings.setMuted(false, false)
    }
    function step(dx, dy) { commit(Math.max(0, Math.min(1, level + (dx - dy) * 0.05))) }

    // Le volume suit le geste sans noyer le serveur de son
    Timer {
        interval: 90
        repeat: true
        running: scene.draft >= 0
        onTriggered: scene.commit(scene.draft)
    }

    painter: (ctx, w, h) => {
        const x = w / 2, y = h / 2, R = reach, v = muted ? 0 : level
        if (compact) {
            glow(ctx, x, y, R, 0.3 + v * 0.4, 0.09)
            for (let i = 0; i < 3; ++i)
                wave(ctx, x, y, R * (0.3 + i * 0.19), v * R * 0.09, t + i * 2, i * 0.07, 7)
            return
        }
        const r = R * (0.3 + level * 0.72)
        glow(ctx, x, y, r * 1.35, 0.15 + v * 0.35, 0.09)
        for (let i = 0; i < 5; ++i)
            wave(ctx, x, y, Math.max(8, r - i * 13), v * (18 - i * 2), t * (1 + i * 0.2) + i, i * 0.05, 8)
    }

    Text {
        anchors.centerIn: parent
        visible: !scene.compact
        text: scene.muted ? qsTr("silence") : Math.round(scene.level * 100)
        color: Theme.textColor
        font.pixelSize: scene.muted ? 30 : 60
        font.weight: Font.Light
    }

    MouseArea {
        anchors.fill: parent
        enabled: !scene.compact && AudioSettings.available
        preventStealing: true

        property point from
        property bool moved: false

        onPressed: mouse => {
            scene.remember(scene.name)
            from = Qt.point(mouse.x, mouse.y)
            moved = false
        }
        onPositionChanged: mouse => {
            moved = moved || Math.hypot(mouse.x - from.x, mouse.y - from.y) > 5
            if (moved)
                scene.draft = Math.max(0, Math.min(1,
                    (Math.hypot(mouse.x - width / 2, mouse.y - height / 2) / scene.reach - 0.3) / 0.72))
        }
        onReleased: {
            if (scene.draft >= 0)
                scene.commit(scene.draft)
            else if (!moved && Math.hypot(from.x - width / 2, from.y - height / 2) < 70)
                AudioSettings.setMuted(false, !scene.muted)
            scene.draft = -1
        }
    }

    Repeater {
        model: scene.compact ? [] : scene.devices

        Rectangle {
            id: pill

            required property var modelData
            required property int index
            // À gauche puis à droite de l'onde
            readonly property real side: index % 2 === 0 ? -1 : 1
            readonly property bool chosen: modelData.id === scene.output.activeDevice

            x: scene.width / 2 + side * (scene.reach * 1.2 + 16) - (side < 0 ? width : 0)
            y: scene.height / 2 - height / 2 + (Math.floor(index / 2) - (Math.ceil(scene.devices.length / 2) - 1) / 2) * 52
            width: Math.min(label.implicitWidth + 32, Math.max(90, scene.width / 2 - scene.reach * 1.2 - 24))
            height: 40
            radius: 20
            color: chosen ? Theme.accentColor : over.hovered ? Theme.surfaceHoverColor : Theme.cardColor
            border.width: activeFocus ? 2 : 0
            border.color: Theme.textColor
            activeFocusOnTab: true

            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.label
            Accessible.checked: chosen
            Keys.onSpacePressed: AudioSettings.selectDevice(false, modelData.id)

            Text {
                id: label

                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: pill.modelData.label
                color: pill.chosen ? Theme.inkColor : Theme.textColor
                font.pixelSize: 13
            }
            HoverHandler {
                id: over
                cursorShape: Qt.PointingHandCursor
            }
            TapHandler { onTapped: AudioSettings.selectDevice(false, pill.modelData.id) }
        }
    }
}
