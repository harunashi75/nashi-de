pragma ComponentBehavior: Bound

import QtQuick
import NashiKit
import NashiArchive

// Compresser, c'est tisser un cocon ; extraire, c'est le laisser éclore
NScene {
    id: view

    required property ArchiveSession session
    property string message: ""

    signal openRequested()
    signal addRequested()

    readonly property bool sealed: session.hasArchive
    readonly property var items: sealed ? session.rows.slice(0, 20)
        : session.staged.slice(0, 20).map(path => ({ name: path.split("/").pop(), path: path, isDir: false }))
    readonly property string home: session.staged.length
        ? session.staged[0].slice(0, Math.max(session.staged[0].lastIndexOf("/"), 1)) : ""

    help: session.busy ? session.busyText
        : sealed ? qsTr("Voici ce que le cocon contient. Fais-le éclore pour sortir les fichiers.")
        : items.length ? qsTr("Touche le cocon pour le tisser. Touche un fichier pour le retirer.")
        : qsTr("Glisse des fichiers ici pour tisser un cocon, ou ouvres-en un.")
    placeholder: sealed ? qsTr("« éclore », « fermer »") : qsTr("Le nom du cocon, puis Entrée pour tisser")
    chips: session.busy ? [qsTr("annuler")]
        : sealed ? [qsTr("éclore ici"), qsTr("fermer")] : [qsTr("ouvrir…"), qsTr("ajouter…")]

    onMessageChanged: if (message !== "") say(message)

    function weave(name) {
        if (session.staged.length === 0 || session.busy)
            return
        session.createArchive(session.fileUrl(home), name || session.suggestedName(), session.formats[0].id)
    }

    onAsked: phrase => {
        if (phrase === qsTr("annuler"))
            session.cancel()
        else if (phrase === qsTr("éclore ici") || (sealed && /^(éclore|extraire|extract)/i.test(phrase)))
            session.extractHere()
        else if (phrase === qsTr("fermer"))
            session.closeArchive()
        else if (phrase === qsTr("ouvrir…"))
            openRequested()
        else if (phrase === qsTr("ajouter…"))
            addRequested()
        else if (!sealed)
            weave(phrase)
    }

    // Les fils du cocon
    Canvas {
        id: silk

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const r = Math.min(view.reach * 0.55, 130)
            const turns = view.sealed || view.session.busy ? 16 : 5
            for (let i = 0; i < turns; ++i) {
                ctx.save()
                ctx.translate(view.cx, view.cy)
                ctx.rotate(i * 0.7 + view.t * (view.session.busy ? 1.2 : 0.15))
                ctx.scale(1, 0.55 + (i % 8) * 0.04)
                ctx.strokeStyle = Theme.hue(view.sealed ? 0.4 : 0.18, -0.1)
                ctx.beginPath()
                ctx.arc(0, 0, r, 0, 2 * Math.PI)
                ctx.stroke()
                ctx.restore()
            }
        }
    }
    onTChanged: silk.requestPaint()
    onSealedChanged: silk.requestPaint()

    NOrb {
        cx: view.cx
        cy: view.cy
        radius: 48
        strength: view.sealed ? 0.4 : 0.12

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: heart.text
        Keys.onReturnPressed: view.sealed ? view.session.extractHere() : view.weave("")

        Text {
            id: heart

            anchors.centerIn: parent
            horizontalAlignment: Text.AlignHCenter
            text: view.session.busy ? (view.session.progress >= 0 ? Math.round(view.session.progress * 100) + " %" : "…")
                : view.sealed ? qsTr("éclore") : view.items.length ? qsTr("tisser") : qsTr("cocon\nvide")
            color: Theme.textColor
            font.pixelSize: 14
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: view.sealed ? view.session.extractHere()
                : view.items.length ? view.weave("") : view.openRequested()
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: view.cy + 58
        visible: view.sealed
        spacing: 4

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            textFormat: Text.PlainText
            text: view.session.archiveName + " · " + view.session.sizeText(view.session.totalSize)
            color: Theme.textColor
            font.pixelSize: 12
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: view.session.folder !== ""
            implicitHeight: 28
            text: "↑ " + view.session.folder
            onClicked: view.session.up()
        }
    }

    Repeater {
        model: view.items

        delegate: NOrb {
            id: thing

            required property var modelData
            required property int index

            readonly property real angle: index / Math.max(1, view.items.length) * 2 * Math.PI - Math.PI / 2
            readonly property real far: view.items.length > 10 && index % 2 ? 0.72 : 1

            cx: view.cx + Math.cos(angle) * far * Math.max(130, view.stageItem.width / 2 - 90)
            cy: view.cy + Math.sin(angle) * far * Math.max(100, view.stageItem.height / 2 - 34)
                + Math.sin(view.t + index) * 2
            radius: modelData.isDir ? 20 : 13
            hue: (index % 6) * 0.07 - 0.18
            strength: modelData.isDir ? 0.15 : 0.7

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: label.text
            Keys.onReturnPressed: touch.clicked(null)

            Text {
                id: label

                anchors { top: parent.bottom; topMargin: 2; horizontalCenter: parent.horizontalCenter }
                width: Math.min(implicitWidth, 120)
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
                text: thing.modelData.name
                color: Theme.textColor
                font.pixelSize: 11
            }
            MouseArea {
                id: touch

                anchors.fill: parent
                anchors.margins: -6
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (!view.sealed)
                        view.session.unstage(thing.index)
                    else if (thing.modelData.isDir)
                        view.session.enter(thing.modelData.path)
                }
            }
        }
    }
}
