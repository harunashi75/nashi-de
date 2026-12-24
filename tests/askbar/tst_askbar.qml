import QtQuick
import QtTest
import NashiUI
import NashiKit

// La barre « Demande » telle que l'utilisateur s'en sert : on écrit, on lit
// les réponses, on choisit au clavier. Les objets du bureau sont faux (ils
// notent leurs appels dans TestLog) ; IntentEngine et NashiCore sont les vrais,
// avec deux capacités de test : le volume, et la luminosité, marquée sensible
// ici pour vérifier qu'une réponse sensible demande un second Entrée.
Item {
    id: root

    width: 900
    height: 760

    Component {
        id: barComponent

        AskBar {
            anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
            width: 640
        }
    }

    SignalSpy {
        id: closed
        signalName: "closeRequested"
    }

    SignalSpy {
        id: left
        signalName: "leaveRequested"
    }

    TestCase {
        id: test

        name: "AskBar"
        when: windowShown

        property var bar: null

        function init() {
            TestLog.clear()
            AiriRemote.awaiting = false
            WorkspaceControl.names = ["Bureau"]
            WorkspaceControl.desktopIds = ["d1"]
            WorkspaceControl.currentIndex = 0
            LauncherSearch.files = []
            TrayService.items = [{ id: "discord", title: "Discord", isMenu: false }, { id: "nm", title: "Réseau", isMenu: true }]
            TrayService.menu = [{ id: 1, label: "Couper", enabled: true, separator: false, submenu: false, toggle: "", checked: false },
                { id: 2, label: "", enabled: true, separator: true, submenu: false, toggle: "", checked: false },
                { id: 3, label: "Wi-Fi", enabled: true, separator: false, submenu: false, toggle: "checkmark", checked: true }]
            ClipboardHistory.entries = [{ id: 7, preview: "bonjour" }]
            bar = createTemporaryObject(barComponent, root)
            verify(bar)
            closed.target = bar
            closed.clear()
            bar.prepare("")
        }

        // Comme si on l'avait tapé : le texte passe par le vrai champ
        function write(text) {
            bar.prepare(text)
            compare(bar.query, text.trim())
        }

        function enter() {
            keyClick(Qt.Key_Return)
        }

        // Tab quitte la ligne vide, jamais une phrase commencée
        function test_tab_leaves_empty_line() {
            left.target = bar
            left.clear()
            keyClick(Qt.Key_Tab)
            compare(left.count, 1)
            write("volume")
            keyClick(Qt.Key_Tab)
            compare(left.count, 1)
        }

        // Descend jusqu'à la réponse « index », comme aux flèches
        function choose(index) {
            while (bar.selected !== index)
                keyClick(Qt.Key_Down)
            enter()
        }

        function indexOfAction(id) {
            const at = bar.actionResults.findIndex(action => action.id === id)
            verify(at >= 0, "action " + id + " absente de " + JSON.stringify(bar.actionResults.map(a => a.id)))
            return bar.topCount + bar.appCount + at
        }

        function test_empty_line_shows_nothing() {
            verify(!bar.searching)
            verify(!bar.panelShown)
            compare(bar.resultCount, 0)
            // Entrée sur une barre vide ne fait rien
            enter()
            compare(TestLog.calls.length, 0)
            compare(closed.count, 0)
        }

        // La ligne vide propose un exemple, qui laisse la place à la saisie
        // et ne change pas derrière une autre fenêtre
        function test_empty_line_suggests() {
            verify(bar.hinting)
            compare(bar.example, 0)
            bar.nextExample()
            compare(bar.example, 1)
            for (let i = 1; i < bar.examples.length; ++i)
                bar.nextExample()
            compare(bar.example, 0)
            write("vol")
            verify(!bar.hinting)
        }

        function test_core_answers_and_runs_a_request() {
            write("volume 30")
            verify(bar.panelShown)
            compare(bar.intent.kind, "volume")
            compare(bar.intentRows.length, 1)
            compare(bar.intentRows[0].title, "Volume à 30 %")
            compare(bar.selected, 0)
            enter()
            compare(TestLog.last(), "Core volume 30")
            compare(closed.count, 1)
        }

        function test_sensitive_request_needs_a_second_enter() {
            write("luminosité 40")
            compare(bar.intent.kind, "brightness")
            verify(bar.intentRows[0].confirm)
            enter()
            // Rien n'est parti : la ligne demande de valider de nouveau
            compare(TestLog.calls.length, 0)
            compare(bar.pendingAction, "intent:0")
            compare(closed.count, 0)
            enter()
            compare(TestLog.last(), "Core brightness 40")
            compare(closed.count, 1)
        }

        function test_typing_again_cancels_the_confirmation() {
            write("luminosité 40")
            enter()
            compare(bar.pendingAction, "intent:0")
            bar.type(" ")
            compare(bar.pendingAction, "")
            // Il faut de nouveau deux Entrée
            enter()
            compare(TestLog.calls.length, 0)
            compare(bar.pendingAction, "intent:0")
            // Une flèche annule aussi
            keyClick(Qt.Key_Down)
            compare(bar.pendingAction, "")
            compare(TestLog.calls.length, 0)
        }

        function test_calculation_is_copied() {
            write("12*8")
            compare(bar.calculation, "96")
            compare(bar.intent, null)
            enter()
            compare(TestLog.last(), "AppLauncher.copyText 96")
            verify(bar.copied)
            // Copier ne ferme pas la barre
            compare(closed.count, 0)
        }

        function test_application_is_launched() {
            write("Fich")
            compare(bar.appCount, 1)
            choose(bar.topCount)
            compare(TestLog.last(), "AppLauncher.launch org.nashi.Files")
            compare(closed.count, 1)
        }

        function test_arrows_move_and_wrap() {
            write("Te")
            verify(bar.resultCount >= 2, "réponses : " + bar.resultCount)
            compare(bar.selected, 0)
            keyClick(Qt.Key_Down)
            compare(bar.selected, 1)
            keyClick(Qt.Key_Up)
            compare(bar.selected, 0)
            keyClick(Qt.Key_Up)
            compare(bar.selected, bar.resultCount - 1)
            // Un nouveau texte revient en haut
            bar.type("r")
            compare(bar.selected, 0)
        }

        function test_settings_page_from_keywords() {
            write("imprimantes")
            choose(indexOfAction("settings:printers"))
            compare(TestLog.last(), "AppLauncher.openSettings printers")
            compare(closed.count, 1)
        }

        // Un mot qui n'est pas dans le titre : il vient des lexiques
        function test_action_from_a_lexicon_word() {
            write("discord")
            verify(bar.actionResults.some(action => action.id === "tray"))
        }

        // Une page que seule la liste de Core connaît
        function test_every_settings_page_is_offered() {
            write("autorisations")
            choose(indexOfAction("settings:permissions"))
            compare(TestLog.last(), "AppLauncher.openSettings permissions")
        }

        function test_session_action_asks_twice() {
            // Le mot entier est une demande pour Airi (qui demandera un oui) ;
            // le début du mot propose l'action de la barre
            write("redémarrer")
            verify(bar.forAiri)
            write("redém")
            verify(!bar.forAiri)
            compare(bar.intent, null)
            choose(indexOfAction("reboot"))
            compare(TestLog.calls.length, 0)
            enter()
            // Par Nashi Core, déjà confirmé : c'est lui qui le note au journal
            compare(TestLog.last(), "Core session.reboot")
        }

        function test_quick_toggles_from_keywords() {
            write("bluetooth")
            if (bar.intent === null) {
                choose(indexOfAction("bluetooth"))
                verify(TestLog.last().startsWith("Core bluetooth."))
            }
        }

        function test_found_file_is_opened() {
            LauncherSearch.files = [{ path: "/home/moi/rapport.pdf", name: "rapport.pdf", folder: "/home/moi", isDir: false }]
            write("rapport")
            compare(bar.fileResults.length, 1)
            choose(bar.topCount + bar.appCount + bar.actionResults.length)
            compare(TestLog.last(), "AppLauncher.openFile /home/moi/rapport.pdf")
            compare(closed.count, 1)
        }

        function test_airi_answers_its_own_question() {
            // Airi attend un oui : « annule » lui répond, il ne défait rien
            AiriRemote.awaiting = true
            write("annule")
            compare(bar.intent, null)
            verify(bar.forAiri)
            enter()
            compare(TestLog.last(), "AiriRemote.ask annule")
        }

        function test_all_apps_view() {
            write("apps")
            verify(bar.showAllApps)
            enter()
            compare(TestLog.calls.length, 0)
            compare(closed.count, 0)
        }

        function test_tray_and_clipboard_are_offered_by_keywords() {
            write("arrière")
            verify(bar.actionResults.some(action => action.id === "tray"))
            write("presse")
            verify(bar.actionResults.some(action => action.id === "clipboard"))
        }

        function test_background_app_is_opened() {
            write("arrière-plan")
            compare(bar.listRows.map(row => row.title), ["Discord", "Réseau"])
            enter()
            compare(TestLog.last(), "TrayService.activate discord")
            compare(closed.count, 1)
            bar.listRows[0].runExtra()
            compare(TestLog.last(), "TrayService.quit discord")
        }

        // Le menu d'une application remplace la liste ; Échap y revient
        function test_background_app_menu() {
            write("arrière-plan")
            choose(1)
            compare(TestLog.last(), "TrayService.openMenu nm")
            compare(closed.count, 0)
            compare(bar.listRows.map(row => row.title), ["Couper", "Wi-Fi"])
            verify(bar.listRows[1].active)
            keyClick(Qt.Key_Escape)
            compare(TestLog.last(), "TrayService.closeMenu")
            compare(bar.listRows.length, 2)
            compare(bar.listRows[0].title, "Discord")
            compare(closed.count, 0)
            // Une application sans « Quitter » reconnu : son menu s'ouvre
            TrayService.quitMissing("nm")
            compare(bar.listRows[0].title, "Couper")
            bar.listRows[0].run()
            compare(TestLog.last(), "TrayService.selectMenuEntry 1")
            compare(closed.count, 1)
        }

        function test_clipboard_entry_is_copied_back() {
            write("presse-papiers")
            compare(bar.listRows[0].title, "bonjour")
            enter()
            compare(TestLog.last(), "ClipboardHistory.restore 7")
            ClipboardHistory.entries = []
            write("presse-papiers")
            compare(bar.listRows.length, 1)
        }

        function test_notifications_waiting() {
            // Dans l'ordre du gestionnaire : la plus récente d'abord
            const list = [{ id: 2, summary: "Récent", appName: "B", actions: ["default", "Ouvrir"] },
                { id: 1, summary: "Ancien", appName: "A", actions: [] }]
            const older = []
            for (let id = 10; id < 16; ++id)
                older.push({ id: id, summary: "Vieux " + id, appName: "C", actions: [] })
            // Au-delà de six, ce sont les plus anciennes qui ne s'affichent pas
            bar.notifications = list.concat(older)
            write("notifications")
            compare(bar.intentRows[0].title, "Récent")
            compare(bar.intentRows.slice(0, 7).map(row => row.title).indexOf("Vieux 14"), -1)
            write("")
            bar.notifications = list
            write("notifications")
            compare(bar.intent.kind, "panel.notifications")
            // La plus récente d'abord, puis « tout marquer comme lu »
            compare(bar.intentRows.slice(0, 2).map(row => row.title), ["Récent", "Ancien"])
            bar.intentRows[0].run()
            compare(TestLog.last(), "NotificationManager.invokeAction 2 default")
            bar.intentRows[1].run()
            compare(TestLog.last(), "NotificationManager.markAsRead 1")
            bar.intentRows[2].run()
            compare(TestLog.last(), "NotificationManager.markAllAsRead")
        }

        function test_no_dock_pulse_or_spaces_any_more() {
            write("pulse")
            verify(!bar.actionResults.some(action => action.id === "pulse"))
            write("vue ensemble")
            verify(!bar.actionResults.some(action => action.id === "overview"))
        }

        function test_escape_closes() {
            write("volume 30")
            keyClick(Qt.Key_Escape)
            compare(closed.count, 1)
            compare(TestLog.calls.length, 0)
        }
    }
}
