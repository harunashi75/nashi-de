pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Ce qu'on peut faire d'un transfert, en mots
Row {
    id: verbs

    required property var session
    required property int torrentId
    required property string name
    required property string status
    required property bool paused
    required property bool finished

    readonly property var words: {
        const list = []
        if (paused || status === "error") {
            if (!finished || session.seedAfter)
                list.push({ act: "resume", text: finished ? qsTr("partage") : qsTr("reprends") })
        } else if (!finished || status === "seeding") {
            list.push({ act: "pause", text: finished ? qsTr("arrête le partage") : qsTr("suspends") })
        }
        const folder = { act: "folder", text: finished ? qsTr("ouvre") : qsTr("ouvre le dossier") }
        if (finished)
            list.unshift(folder)
        else if (status !== "metadata")
            list.push(folder)
        list.push({ act: "remove", text: qsTr("retire") })
        return list
    }

    signal removeRequested()

    function act(what) {
        if (what === "folder")
            session.openFolder(torrentId)
        else if (what === "remove")
            removeRequested()
        else
            session.setPaused(torrentId, what === "pause")
    }

    spacing: 18

    Repeater {
        model: verbs.words

        delegate: Text {
            required property var modelData

            text: modelData.text
            color: press.lit ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            NPress { id: press; name: parent.modelData.text + " " + verbs.name; onClicked: verbs.act(parent.modelData.act) }
        }
    }
}
