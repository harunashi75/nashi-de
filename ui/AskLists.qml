import QtQuick
import NashiUI

// Les listes de la ligne d'intention : ce qui tourne en arrière-plan (et le menu
// d'une de ces applications), ce qui a été copié, les notifications en attente
Item {
    id: lists

    // Ce qui est écrit, sans espaces autour
    property string query: ""
    property var notifications: []
    // D'où part le menu d'une application en arrière-plan
    property point menuPoint: Qt.point(0, 0)

    signal closeRequested()

    // Le menu ouvert d'une application en arrière-plan
    property bool trayMenu: false

    readonly property string listName: {
        if (query === "")
            return ""
        if (trayMenu)
            return "menu"
        const list = IntentEngine.listFor(query)
        return list === "apps" ? "" : list
    }
    readonly property var rows: listName === "tray" ? trayRows()
        : listName === "menu" ? menuRows()
        : listName === "clipboard" ? clipboardRows() : []

    function notificationRows() {
        // La plus récente arrive en premier
        const rows = notifications.slice(0, 6).map(n => Object.assign(
            row("shell-bell", n.summary || n.appName, n.appName, () => {
                const actions = n.actions ?? []
                if (actions.indexOf("default") % 2 === 0)
                    NotificationManager.invokeAction(n.id, "default")
                else
                    NotificationManager.markAsRead(n.id)
                closeRequested()
            }), { keep: false }))
        if (rows.length > 0)
            rows.push(row("shell-bell-off", qsTr("Tout marquer comme lu"), "", () => {
                NotificationManager.markAllAsRead()
                closeRequested()
            }))
        return rows
    }

    function trayRows() {
        const items = TrayService.items
        if (items.length === 0)
            return [row("shell-settings", qsTr("Rien ne tourne en arrière-plan"), "", () => closeRequested())]
        return items.map(item => Object.assign(row("shell-settings", item.title || item.id,
            item.isMenu ? qsTr("menu") : qsTr("ouvrir"), () => {
                if (item.isMenu) {
                    TrayService.openMenu(item.id, menuPoint)
                    trayMenu = true
                } else {
                    TrayService.activate(item.id, menuPoint)
                    closeRequested()
                }
            }), { extra: qsTr("quitter"), runExtra: () => TrayService.quit(item.id) }))
    }

    // Pas de « Quitter » reconnu : le menu de l'application, à choisir à la main
    Connections {
        target: TrayService

        function onQuitMissing(itemId) {
            if (lists.listName !== "tray")
                return
            TrayService.openMenu(itemId, lists.menuPoint)
            lists.trayMenu = true
        }
    }

    function menuRows() {
        const rows = []
        if (TrayService.menuHasParent)
            rows.push(row("action-run", "←  " + qsTr("Retour"), "", () => TrayService.menuBack()))
        TrayService.menu.forEach(entry => {
            if (entry.separator || !entry.enabled || entry.label === "")
                return
            rows.push(Object.assign(row("action-run", entry.label, entry.submenu ? "›" : "", () => {
                TrayService.selectMenuEntry(entry.id, entry.submenu, 0)
                if (!entry.submenu) {
                    trayMenu = false
                    closeRequested()
                }
            }), { active: entry.toggle !== "" && entry.checked }))
        })
        return rows
    }

    function clipboardRows() {
        const entries = ClipboardHistory.entries
        if (entries.length === 0)
            return [row("action-run", qsTr("Rien n’a été copié"), "", () => closeRequested())]
        return entries.slice(0, 8).map(entry => row("action-run", entry.preview, qsTr("recopier"), () => {
            ClipboardHistory.restore(entry.id)
            closeRequested()
        }))
    }

    function closeMenu() {
        if (trayMenu) {
            trayMenu = false
            TrayService.closeMenu()
        }
    }

    // Une ligne : ce qu'elle dit et ce qu'elle fait
    function row(glyph, title, subtitle, run, confirm) {
        return { glyph: glyph, title: title, subtitle: subtitle, run: run, confirm: confirm === true }
    }
}
