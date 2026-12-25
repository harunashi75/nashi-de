import QtQuick
import NashiKit

// Un transfert en route ou en pause : son nom en grand, un trait de lumière
// pour l'avancement, et une phrase. Au survol, les verbes au bout.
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
    required property int peers
    required property string error

    signal removeRequested(int id, string name)

    readonly property bool still: status === "paused"
    readonly property bool broken: status === "error"
    readonly property bool open: hover.hovered || Theme.within(Window.activeFocusItem, row)

    // Le temps qui reste, à la vitesse du moment ; arrondi, il ne clignote pas
    readonly property string remaining: {
        if (status !== "downloading" || downRate <= 0)
            return ""
        const seconds = (size - done) / downRate
        if (seconds < 60)
            return qsTr("encore %1 s").arg(Math.max(5, Math.ceil(seconds / 5) * 5))
        if (seconds < 3600)
            return qsTr("encore %1 min").arg(Math.round(seconds / 60))
        if (seconds < 86400)
            return qsTr("encore %1 h").arg(Math.round(seconds / 3600))
        return qsTr("encore plus d’un jour")
    }

    readonly property string said: {
        if (broken)
            return error
        if (status === "metadata")
            return qsTr("cherche ses informations") + " · " + qsTr("%n pair(s)", "", peers)
        const parts = [qsTr("%1 % de %2").arg(Math.floor(progress * 100)).arg(session.formatSize(size))]
        if (status === "checking")
            parts.unshift(qsTr("se vérifie"))
        if (status === "downloading") {
            if (downRate > 0)
                parts.push(remaining, session.formatSize(downRate) + "/s")
            parts.push(peers > 0 ? qsTr("%n pair(s)", "", peers) : qsTr("attend quelqu’un"))
        }
        return parts.join(" · ")
    }

    height: label.height + 30 + words.height

    HoverHandler { id: hover }

    Text {
        id: label

        width: parent.width
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        text: row.name
        color: row.still ? Theme.mutedTextColor : Theme.textColor
        font.pixelSize: Theme.scaled(row.still ? 18 : 24)
        font.weight: Font.Light
    }

    Rectangle {
        id: track

        y: label.height + 12
        width: parent.width
        height: 2
        color: Theme.lineColor

        // La lueur, puis le trait
        Rectangle {
            anchors.centerIn: light
            width: light.width + 6
            height: 8
            radius: 4
            visible: !row.still && !row.broken && light.width > 0
            color: Theme.withAlpha(Theme.accentColor, 0.18)
        }
        Rectangle {
            id: light

            width: parent.width * Math.max(0, Math.min(1, row.progress))
            height: 2
            color: row.broken ? Theme.dangerColor : row.still ? Theme.subtleTextColor : Theme.accentColor
            Behavior on width {
                enabled: !Theme.reduceMotion
                NumberAnimation { duration: Theme.motionSlow }
            }
        }
    }

    Text {
        id: words

        y: track.y + 14
        width: parent.width - (row.open ? verbs.width + 24 : 0)
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: row.said
        color: row.broken ? Theme.dangerColor : Theme.mutedTextColor
        font.pixelSize: Theme.scaled(14)
    }
    TorrentVerbs {
        id: verbs

        anchors.right: parent.right
        y: words.y + (words.height - height) / 2
        opacity: row.open ? 1 : 0
        session: row.session
        torrentId: row.torrentId
        name: row.name
        status: row.status
        paused: row.paused
        finished: row.finished
        onRemoveRequested: row.removeRequested(row.torrentId, row.name)
    }
}
