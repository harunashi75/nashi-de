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
            width: 760
        }
    }

    SignalSpy {
        id: closed
        signalName: "closeRequested"
    }

    SignalSpy {
        id: pulse
        signalName: "pulseRequested"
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
            bar = createTemporaryObject(barComponent, root)
            verify(bar)
            closed.target = bar
            closed.clear()
            pulse.target = bar
            pulse.clear()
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

        // Descend jusqu'à la réponse « index », comme aux flèches
        function choose(index) {
            while (bar.selected !== index)
                keyClick(Qt.Key_Down)
            enter()
        }

        function indexOfAction(id) {
            const at = bar.actionResults.findIndex(action => action.id === id)
            verify(at >= 0, "action " + id + " absente de " + JSON.stringify(bar.actionResults.map(a => a.id)))
            return bar.topCount + bar.appCount + bar.spaceCount + at
        }

        function test_empty_bar_shows_only_suggestions() {
            verify(!bar.searching)
            verify(!bar.panelShown)
            verify(bar.chipsShown)
            compare(bar.resultCount, 0)
            // Entrée sur une barre vide ne fait rien
            enter()
            compare(TestLog.calls.length, 0)
            compare(closed.count, 0)
        }

        function test_core_answers_and_runs_a_request() {
            write("volume 30")
            verify(bar.panelShown)
            verify(!bar.chipsShown)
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

        function test_slash_commands_play_airi_tricks() {
            const spy = createTemporaryQmlObject("import QtTest; SignalSpy { signalName: 'airiTrick' }", root)
            spy.target = bar
            write("/")
            compare(bar.intentRows.length, bar.tricks.length)
            // « /de » : le dé d'abord, puis ce qui commence pareil
            write("/de")
            compare(bar.intentRows[0].subtitle, "/de")
            write("/danse")
            compare(bar.intentRows.length, 1)
            enter()
            compare(spy.count, 1)
            compare(spy.signalArguments[0][0], "dance")
            compare(closed.count, 1)
            // Les commandes d'Airi ne sont pas des tours
            write("/souvenirs")
            compare(bar.trickRows.length, 0)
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
            compare(TestLog.last(), "PowerControl.reboot")
        }

        function test_quick_toggles_from_keywords() {
            write("bluetooth")
            if (bar.intent === null) {
                choose(indexOfAction("bluetooth"))
                compare(TestLog.last(), "BluetoothControl.toggleBluetooth")
            }
            write("pulse")
            if (bar.intent === null) {
                choose(indexOfAction("pulse"))
                compare(pulse.count, 1)
            }
        }

        function test_workspaces_are_found_by_name() {
            WorkspaceControl.names = ["Travail", "Web", "Média"]
            WorkspaceControl.desktopIds = ["d1", "d2", "d3"]
            write("média")
            compare(bar.spaceResults.length, 1)
            compare(bar.spaceResults[0].name, "Média")
            choose(bar.topCount + bar.appCount)
            compare(TestLog.last(), "WorkspaceControl.activate 2")
            compare(closed.count, 1)
        }

        function test_workspaces_need_two_spaces() {
            write("espaces")
            compare(bar.spaceResults.length, 0)
            WorkspaceControl.names = ["Travail", "Web"]
            WorkspaceControl.desktopIds = ["d1", "d2"]
            write("espaces")
            compare(bar.spaceResults.length, 2)
        }

        function test_found_file_is_opened() {
            LauncherSearch.files = [{ path: "/home/moi/rapport.pdf", name: "rapport.pdf", folder: "/home/moi", isDir: false }]
            write("rapport")
            compare(bar.fileResults.length, 1)
            choose(bar.topCount + bar.appCount + bar.spaceCount + bar.actionResults.length)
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

        function test_escape_closes() {
            write("volume 30")
            keyClick(Qt.Key_Escape)
            compare(closed.count, 1)
            compare(TestLog.calls.length, 0)
        }

        function test_clear_button_empties_the_bar() {
            write("volume 30")
            const clear = findByName(bar, "Effacer")
            verify(clear, "bouton Effacer introuvable")
            mouseClick(clear)
            compare(bar.query, "")
            verify(!bar.panelShown)
        }

        function test_suggestion_chip_fills_the_bar() {
            const chip = findByText(bar, "volume 30")
            verify(chip, "suggestion « volume 30 » introuvable")
            mouseClick(chip)
            compare(bar.query, "volume 30")
            compare(bar.intent.kind, "volume")
        }

        // Un élément visible par son nom accessible, ou par son texte
        function findByName(item, name) {
            if (item.visible && item.Accessible && item.Accessible.name === name && item.width > 0)
                return item
            for (let i = 0; i < item.children.length; ++i) {
                const found = findByName(item.children[i], name)
                if (found)
                    return found
            }
            return null
        }

        function findByText(item, text) {
            if (item.visible && item.text === text && item.width > 0 && item.clicked !== undefined)
                return item
            for (let i = 0; i < item.children.length; ++i) {
                const found = findByText(item.children[i], text)
                if (found)
                    return found
            }
            return null
        }
    }
}
