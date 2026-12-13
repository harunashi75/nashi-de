pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Pdf
import NashiKit

// Les pages forment un horizon. On le fait glisser, on touche la page du
// centre pour la lire, on lui accroche une étoile pour la retrouver.
NScene {
    id: view

    required property var document
    property int readingPage: 0

    signal read(int page)
    signal searched(string text)

    readonly property int pages: document.status === PdfDocument.Ready ? document.pageCount : 0
    property real position: 0
    readonly property int middle: Math.max(0, Math.min(pages - 1, Math.round(position)))
    readonly property var shelf: JSON.parse(memory.stars)
    readonly property var stars: shelf[document.source.toString()] ?? []

    help: qsTr("Glisse l’horizon pour parcourir, touche la page du centre pour la lire, ☆ pour la retrouver.")
    placeholder: qsTr("Un numéro de page, ou des mots à chercher")

    onVisibleChanged: if (visible) position = readingPage
    onPagesChanged: position = 0

    Settings {
        id: memory

        category: "orbit"
        property string stars: "{}"
    }

    function star(page) {
        const all = JSON.parse(memory.stars)
        const list = all[document.source.toString()] ?? []
        all[document.source.toString()] = list.indexOf(page) >= 0
            ? list.filter(p => p !== page) : list.concat([page]).sort((a, b) => a - b)
        memory.stars = JSON.stringify(all)
    }

    function go(page) {
        glide.to = Math.max(0, Math.min(pages - 1, page))
        glide.restart()
    }

    NumberAnimation {
        id: glide
        target: view
        property: "position"
        duration: 450 * Theme.motionScale
        easing.type: Easing.OutCubic
    }

    onAsked: phrase => {
        if (/^\d+$/.test(phrase))
            go(Number(phrase) - 1)
        else
            searched(phrase)
    }

    readonly property real pageHeight: Math.max(120, stageItem.height - 90)

    MouseArea {
        anchors.fill: parent

        property real last
        property real travelled: 0

        onPressed: mouse => {
            glide.stop()
            last = mouse.x
            travelled = 0
        }
        onPositionChanged: mouse => {
            view.position = Math.max(0, Math.min(view.pages - 1, view.position - (mouse.x - last) / 160))
            travelled += Math.abs(mouse.x - last)
            last = mouse.x
        }
        onReleased: mouse => {
            if (travelled > 8) {
                view.go(Math.round(view.position))
                return
            }
            const half = view.pageHeight * 0.36
            if (Math.abs(mouse.x - view.cx) < half)
                view.read(view.middle)
            else
                view.go(view.middle + (mouse.x > view.cx ? 1 : -1))
        }
        onWheel: wheel => view.go((glide.running ? Math.round(glide.to) : view.middle) + (wheel.angleDelta.y > 0 ? -1 : 1))
    }

    Repeater {
        model: 7

        delegate: Item {
            id: sheet

            required property int index

            readonly property int page: view.middle + index - 3
            readonly property real away: page - view.position
            readonly property real shrink: 1 - Math.min(Math.abs(away), 3) * 0.19
            readonly property size points: page >= 0 && page < view.pages ? view.document.pagePointSize(page) : Qt.size(1, 1.414)

            visible: page >= 0 && page < view.pages
            z: 10 - Math.abs(away)
            opacity: 1 - Math.min(Math.abs(away), 3) * 0.24
            height: view.pageHeight * shrink
            width: Math.min(height * points.width / Math.max(1, points.height), view.stageItem.width * 0.6)
            x: view.cx - width / 2 + Math.sign(away) * (Math.min(Math.abs(away), 1) * view.pageHeight * 0.6
                + Math.max(0, Math.abs(away) - 1) * view.pageHeight * 0.26)
            y: view.cy - height / 2 - 24 + away * away * 4

            Rectangle {
                anchors.fill: parent
                anchors.margins: -1
                color: "#ffffff"
                border.color: Theme.withAlpha(Theme.accentColor, 0.6)
                radius: 4
            }
            PdfPageImage {
                // Qt ignore le numéro tant que l'image n'est pas chargée
                function settle() {
                    if (status === Image.Ready && sheet.visible && currentFrame !== sheet.page)
                        currentFrame = sheet.page
                }

                readonly property int wanted: sheet.page
                onWantedChanged: settle()
                onStatusChanged: settle()
                anchors.fill: parent
                anchors.margins: 2
                document: view.document
                sourceSize.height: Math.round(view.pageHeight)
                asynchronous: true
                fillMode: Image.PreserveAspectFit
            }
            Text {
                anchors { top: parent.bottom; topMargin: 4; horizontalCenter: parent.horizontalCenter }
                text: (view.stars.indexOf(sheet.page) >= 0 ? "★ " : "") + (sheet.page + 1)
                color: view.stars.indexOf(sheet.page) >= 0 ? Theme.accentTextColor : Theme.mutedTextColor
                font.pixelSize: 11
            }
        }
    }

    // Les étoiles posées, à retoucher
    Row {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 2 }
        spacing: 6
        z: 20

        NPill {
            implicitHeight: 28
            text: view.stars.indexOf(view.middle) >= 0 ? "★" : "☆"
            selected: view.stars.indexOf(view.middle) >= 0
            Accessible.name: qsTr("Étoile sur la page %1").arg(view.middle + 1)
            onClicked: view.star(view.middle)
        }
        Repeater {
            model: view.stars.slice(0, 10)

            delegate: NPill {
                required property int modelData

                implicitHeight: 28
                text: "★ " + (modelData + 1)
                onClicked: view.go(modelData)
            }
        }
    }
}
