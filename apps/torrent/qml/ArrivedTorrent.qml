import QtQuick
import NashiKit

// Un transfert arrivé : son nom, puis sa taille et le jour, en petit. Au
// survol, les verbes prennent la place de la date.
Item {
    id: item

    required property var session
    required property int torrentId
    required property string name
    required property string status
    required property bool paused
    required property bool finished
    required property real size
    required property real upRate
    required property date finishedAt

    signal removeRequested(int id, string name)

    readonly property bool open: hover.hovered || Theme.within(Window.activeFocusItem, item)

    function dayOf(date) {
        if (isNaN(date.getTime()))
            return ""
        const now = new Date()
        const midnight = d => new Date(d.getFullYear(), d.getMonth(), d.getDate()).getTime()
        const days = Math.round((midnight(now) - midnight(date)) / 86400000)
        if (days <= 0)
            return qsTr("aujourd’hui")
        if (days === 1)
            return qsTr("hier")
        return date.toLocaleDateString(Qt.locale(), days < 7 ? "dddd"
            : date.getFullYear() === now.getFullYear() ? qsTr("d MMM") : qsTr("d MMM yyyy"))
    }

    height: label.height + 4 + said.height

    HoverHandler { id: hover }

    Text {
        id: label

        width: parent.width
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        text: item.name
        color: Theme.textColor
        font.pixelSize: Theme.scaled(15)

        NPress { onClicked: item.session.openFolder(item.torrentId) }
    }
    Text {
        id: said

        y: label.height + 4
        width: parent.width
        // Transparent plutôt que caché : la rangée garde sa hauteur
        opacity: item.open ? 0 : 1
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: [item.session.formatSize(item.size), item.dayOf(item.finishedAt),
            item.status === "seeding" ? qsTr("partagé") + (item.upRate > 0 ? " ↑ " + item.session.formatSize(item.upRate) + "/s" : "") : ""]
            .filter(part => part !== "").join(" · ")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.fontSmall
    }
    TorrentVerbs {
        y: said.y
        // Au clavier, les verbes doivent rester atteignables
        opacity: item.open ? 1 : 0
        session: item.session
        torrentId: item.torrentId
        name: item.name
        status: item.status
        paused: item.paused
        finished: item.finished
        onRemoveRequested: item.removeRequested(item.torrentId, item.name)
    }
}
