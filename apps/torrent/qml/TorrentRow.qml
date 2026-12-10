import QtQuick
import QtQuick.Layouts
import NashiKit

// Un transfert (maquette 1.3.5 : nom, pause, retrait, barre, état)
Rectangle {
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
            return qsTr("Recherche des informations…") + " · " + qsTr("%n pair(s)", "", peers)
        const percent = qsTr("%1 %").arg(Math.floor(progress * 100))
        if (status === "checking")
            return qsTr("Vérification") + " · " + percent
        const amount = finished ? session.formatSize(size)
            : qsTr("%1 sur %2").arg(session.formatSize(done)).arg(session.formatSize(size))
        const parts = [status === "done" ? qsTr("Terminé")
            : status === "paused" ? qsTr("En pause")
            : status === "seeding" ? qsTr("En partage") : qsTr("En cours")]
        if (!finished)
            parts.push(percent)
        parts.push(amount)
        if (status === "downloading") {
            parts.push("↓ " + session.formatSize(downRate) + "/s")
            parts.push(qsTr("%n pair(s)", "", peers))
        }
        if (status === "seeding")
            parts.push("↑ " + session.formatSize(upRate) + "/s")
        return parts.join(" · ")
    }

    visible: matches
    height: matches ? content.implicitHeight + 28 : 0
    radius: 18
    color: Theme.surfaceColor

    ColumnLayout {
        id: content

        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: row.name
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
            }
            NButton {
                visible: row.finished
                text: qsTr("Dossier")
                onClicked: row.session.openFolder(row.torrentId)
            }
            NButton {
                text: row.paused || row.status === "error" ? "▶" : "Ⅱ"
                Accessible.name: row.paused ? qsTr("Reprendre %1").arg(row.name)
                    : qsTr("Suspendre %1").arg(row.name)
                // Terminé : rien à reprendre, sauf pour partager
                enabled: !row.finished || row.session.seedAfter
                onClicked: row.session.setPaused(row.torrentId, !(row.paused || row.status === "error"))
            }
            NButton {
                text: "×"
                Accessible.name: qsTr("Retirer %1").arg(row.name)
                onClicked: row.removeRequested(row.torrentId, row.name)
            }
        }
        Rectangle {
            Layout.fillWidth: true
            height: 8
            radius: 4
            color: Theme.surfaceHoverColor

            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, row.progress))
                height: parent.height
                radius: 4
                color: row.status === "error" ? Theme.dangerColor : Theme.accentColor
            }
        }
        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: row.detail
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
    }
}
