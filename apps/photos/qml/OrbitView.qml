pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Effects
import NashiKit
import NashiPhotos

// Plus de grille : les souvenirs forment une spirale, les plus récents devant.
// On la fait tourner pour remonter le temps.
NScene {
    id: view

    required property var library

    signal opened(url url)
    signal browse()

    // Position dans la spirale, en photos
    property real turn: 0
    property var photos: []
    readonly property int base: Math.max(0, Math.floor(turn) - 1)

    help: photos.length
        ? qsTr("Fais tourner la spirale pour remonter le temps, touche un souvenir pour y entrer.")
        : qsTr("Aucune image dans ton dossier Images. Touche « ouvrir » ou dépose des photos ici.")
    placeholder: qsTr("Retrouve : « décembre », « lac », « 2025 »")
    chips: [qsTr("ouvrir…")]

    function reload() {
        photos = library.timeline(StandardPaths.writableLocation(StandardPaths.PicturesLocation))
        turn = Math.max(0, Math.min(turn, photos.length - 1))
    }
    onVisibleChanged: if (visible) reload()
    Component.onCompleted: if (visible) reload()

    function month(ms) { return new Date(ms).toLocaleDateString(Qt.locale(), "MMMM yyyy") }

    onAsked: phrase => {
        if (phrase === qsTr("ouvrir…")) {
            browse()
            return
        }
        const wanted = phrase.toLocaleLowerCase()
        const index = photos.findIndex(p => (p.name + " " + p.folder + " " + month(p.modified)).toLocaleLowerCase().includes(wanted))
        if (index < 0) {
            say(qsTr("Aucun souvenir de ce nom."))
            return
        }
        glide.to = index
        glide.restart()
        say(month(photos[index].modified))
    }

    NumberAnimation {
        id: glide
        target: view
        property: "turn"
        duration: 600 * Theme.motionScale
        easing.type: Easing.InOutCubic
    }

    function roll(by) {
        glide.stop()
        turn = Math.max(0, Math.min(photos.length - 1, turn + by))
    }

    MouseArea {
        anchors.fill: parent

        property real last

        onPressed: mouse => last = mouse.x + mouse.y
        onPositionChanged: mouse => {
            view.roll(-(mouse.x + mouse.y - last) / 70)
            last = mouse.x + mouse.y
        }
        onWheel: wheel => view.roll(-wheel.angleDelta.y / 120)
    }

    Text {
        anchors.centerIn: parent
        visible: view.photos.length > 0
        text: view.photos.length ? view.month(view.photos[Math.min(view.photos.length - 1, Math.round(view.turn))].modified) : ""
        color: Theme.textColor
        font.pixelSize: 24
        font.weight: Font.Light
    }

    Repeater {
        model: 14

        delegate: Item {
            id: memory

            required property int index

            readonly property int photo: view.base + index
            readonly property var entry: view.photos[photo]
            // Distance dans le temps : 0 devant, puis de plus en plus loin
            readonly property real depth: photo - view.turn
            readonly property real near: 1 / (1 + Math.max(depth, -0.6) * 0.28)
            readonly property real angle: depth * 0.62 + 0.9

            visible: !!entry && depth > -1.4
            z: 100 - depth
            opacity: Math.max(0, Math.min(1, 1 - depth / 14)) * Math.max(0, Math.min(1, depth + 1.4))
            width: Math.min(230, view.reach * 0.85) * near
            height: width * 0.7
            x: view.cx + Math.cos(angle) * Math.max(120, view.stageItem.width / 2 - 150) * (1 - near * 0.3) - width / 2
            y: view.cy + Math.sin(angle) * (view.stageItem.height / 2 - 90) * (1 - near * 0.2) - height / 2

            activeFocusOnTab: visible
            Accessible.role: Accessible.Button
            Accessible.name: entry ? entry.name : ""
            Keys.onReturnPressed: view.opened(entry.url)

            Image {
                id: picture

                anchors.fill: parent
                source: memory.entry ? memory.entry.url : ""
                sourceSize: Qt.size(460, 322)
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                autoTransform: true
                visible: false
            }
            Rectangle {
                id: round

                anchors.fill: parent
                radius: 14
                visible: false
                layer.enabled: true
            }
            MultiEffect {
                anchors.fill: parent
                source: picture
                maskEnabled: true
                maskSource: round
            }
            Rectangle {
                anchors.fill: parent
                radius: 14
                color: "transparent"
                border.width: memory.activeFocus || touch.containsMouse ? 2 : 1
                border.color: Theme.withAlpha(Theme.accentColor, touch.containsMouse ? 1 : 0.4)
            }

            MouseArea {
                id: touch

                property point from
                property bool moved: false

                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                preventStealing: true
                onPressed: mouse => {
                    from = mapToItem(view.stageItem, mouse.x, mouse.y)
                    moved = false
                }
                onPositionChanged: mouse => {
                    if (!pressed)
                        return
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    if (!moved && Math.hypot(at.x - from.x, at.y - from.y) < 8)
                        return
                    moved = true
                    view.roll(-(at.x - from.x + at.y - from.y) / 70)
                    from = at
                }
                onReleased: if (!moved) view.opened(memory.entry.url)
                onWheel: wheel => view.roll(-wheel.angleDelta.y / 120)
            }
        }
    }
}
