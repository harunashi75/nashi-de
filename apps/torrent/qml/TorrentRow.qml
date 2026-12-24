import QtQuick
import NashiKit

// Un transfert, en Calme (comme une rangée de Lieux) : le nom à gauche, son
// état en pâle à droite, un trait de lumière fin dessous pour l'avancement.
// Au survol, l'état laisse la place aux verbes.
Item {
    id: row

    required property var session
    required property int torrentId
    required property string name
    required property string status
    required property bool paused
    required property bool finished
    required property real progress
    required property real size
    required property real done
    required property real downRate
    required property real upRate
    required property int peers
    required property string error
    property string filter: "all"

    signal removeRequested(int id, string name)

    readonly property bool matches: filter === "all"
        || (filter === "done" && finished)
        || (filter === "paused" && !finished && paused)
        || (filter === "active" && !finished && !paused)

    readonly property string detail: {
        if (status === "error")
            return error
        if (status === "metadata")
            return qsTr("cherche ses informations") + " · " + qsTr("%n pair(s)", "", peers)
        const percent = qsTr("%1 %").arg(Math.floor(progress * 100))
        if (status === "checking")
            return qsTr("se vérifie") + " · " + percent
        if (finished)
            return (status === "seeding" ? qsTr("partagé") + " · ↑ " + session.formatSize(upRate) + "/s · "
                : qsTr("terminé") + " · ") + session.formatSize(size)
        const parts = [status === "paused" ? qsTr("en pause") : percent,
            qsTr("%1 sur %2").arg(session.formatSize(done)).arg(session.formatSize(size))]
        if (status === "downloading") {
            parts.push("↓ " + session.formatSize(downRate) + "/s")
            parts.push(qsTr("%n pair(s)", "", peers))
        }
        return parts.join(" · ")
    }

    readonly property var verbs: {
        const words = []
        if (finished)
            words.push(qsTr("ouvre le dossier"))
        if (paused || status === "error") {
            if (!finished || session.seedAfter)
                words.push(qsTr("reprends"))
        } else if (!finished || status === "seeding") {
            words.push(qsTr("suspends"))
        }
        words.push(qsTr("retire"))
        return words
    }

    function act(word) {
        if (word === qsTr("ouvre le dossier"))
            session.openFolder(torrentId)
        else if (word === qsTr("reprends"))
            session.setPaused(torrentId, false)
        else if (word === qsTr("suspends"))
            session.setPaused(torrentId, true)
        else if (word === qsTr("retire"))
            removeRequested(torrentId, name)
    }

    visible: matches
    implicitHeight: matches ? 50 : 0

    HoverHandler { id: hover }

    // Les verbes viennent au survol, ou quand le clavier est dans la rangée
    readonly property bool open: hover.hovered || Theme.within(Window.activeFocusItem, row)

    Text {
        id: label

        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, parent.width - (row.open ? verbRow.width : info.width) - 40)
        textFormat: Text.PlainText
        text: row.name
        elide: Text.ElideMiddle
        color: row.finished && !row.open ? Theme.mutedTextColor : Theme.textColor
        font.pixelSize: Theme.scaled(17)

        // Entrée : le premier verbe
        NPress { mouse: false; onClicked: row.act(row.verbs[0]) }
    }

    Text {
        id: info

        anchors.right: parent.right
        anchors.baseline: label.baseline
        width: Math.min(implicitWidth, parent.width * 0.55)
        visible: !row.open
        horizontalAlignment: Text.AlignRight
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: row.detail
        color: row.status === "error" ? Theme.dangerColor : Theme.subtleTextColor
        font.pixelSize: Theme.fontSmall
    }

    Row {
        id: verbRow

        anchors.right: parent.right
        anchors.baseline: label.baseline
        visible: row.open
        spacing: 18

        Repeater {
            model: row.verbs

            delegate: Text {
                required property string modelData

                text: modelData
                color: verbPress.lit ? Theme.textColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
                NPress { id: verbPress; name: parent.modelData + " " + row.name; onClicked: row.act(parent.modelData) }
            }
        }
    }

    // L'avancement : un trait fin, lumière tant que ça descend
    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6
        width: parent.width * Math.max(0, Math.min(1, row.progress))
        height: 1
        visible: !row.finished || row.status === "error"
        color: row.status === "error" ? Theme.dangerColor
            : row.paused ? Theme.subtleTextColor : Theme.accentColor
        Behavior on width {
            enabled: !Theme.reduceMotion
            NumberAnimation { duration: Theme.motionSlow }
        }
    }
}
