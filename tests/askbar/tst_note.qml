import QtQuick
import QtTest
import NashiUI

// Une notification écrite au-dessus de la ligne : sa phrase, « voir » si elle
// propose quelque chose, « plus tard » sinon
Item {
    id: root

    width: 700
    height: 100

    Component {
        id: noteComponent

        NoteLine {
            y: 40
            width: 520
        }
    }

    SignalSpy { id: acted; signalName: "acted" }
    SignalSpy { id: later; signalName: "later" }

    TestCase {
        name: "NoteLine"
        when: windowShown

        property var line: null

        function init() {
            mouseMove(root, 1, 1)
            line = createTemporaryObject(noteComponent, root)
            acted.target = line
            later.target = line
            acted.clear()
            later.clear()
        }

        function test_store() {
            line.note = { id: 4, appName: "Store", summary: "12 mises à jour disponibles", body: "", actions: ["default", "View"], urgency: 1 }
            tryCompare(line, "opacity", 1)
            compare(line.Accessible.name, "12 mises à jour disponibles")
            // Dans la langue de Nashi, pas celle de l'application
            compare(findChild(line, "act").text, qsTr("voir"))
            mouseClick(findChild(line, "act"))
            compare(acted.count, 1)
            compare(acted.signalArguments[0][0], "default")
        }

        function test_plain() {
            line.note = { id: 5, appName: "Chat", summary: "Léa", body: "<b>à</b> 8 h\n&amp; demie", actions: [], urgency: 1 }
            tryCompare(line, "opacity", 1)
            compare(line.Accessible.name, "Léa · à 8 h & demie")
            verify(!findChild(line, "act").visible)
            mouseClick(findChild(line, "later"))
            compare(later.count, 1)
        }

        function test_ownButton() {
            line.note = { id: 6, appName: "Chat", summary: "Léa", body: "", actions: ["reply", "Répondre"], urgency: 1 }
            tryCompare(line, "opacity", 1)
            compare(findChild(line, "act").text, "Répondre")
            mouseClick(findChild(line, "act"))
            compare(acted.signalArguments[0][0], "reply")
        }

        // Une phrase trop longue se coupe, les mots restent
        function test_long() {
            line.note = { id: 7, appName: "X", summary: "mot ".repeat(200), body: "", actions: ["default", ""], urgency: 1 }
            tryCompare(line, "opacity", 1)
            const words = findChild(line, "later")
            verify(words.mapToItem(line, words.width, 0).x <= line.width + 1)
            line.note = null
            tryCompare(line, "visible", false)
        }
    }
}
