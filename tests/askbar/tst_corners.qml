import QtQuick
import QtTest
import NashiUI

// Les coins du bas : l'heure à droite, rien à gauche tant que tout va bien.
Item {
    id: root

    width: 1000
    height: 40

    Component {
        id: cornersComponent
        CornerNotes { width: 1000; height: 16 }
    }

    TestCase {
        name: "CornerNotes"
        when: windowShown

        property var corners: null

        function init() {
            corners = createTemporaryObject(cornersComponent, root)
        }

        function seen(name) {
            return findChild(corners, name).wanted
        }

        function test_quietWhenAllIsWell() {
            verify(seen("time") !== "")
            compare(findChild(corners, "left").width, 0)
            compare(seen("battery"), "")
        }

        // Sur un portable, le pourcentage est toujours à côté de l'heure ;
        // l'alerte ne le répète pas, et se tait dès qu'on branche
        function test_battery() {
            corners.batteryAvailable = true
            corners.batteryPercent = 72
            verify(seen("battery").includes("72"))
            compare(seen("low"), "")
            corners.batteryPercent = 15
            verify(seen("low") !== "")
            verify(!seen("low").includes("15"))
            corners.batteryCharging = true
            compare(seen("low"), "")
        }

        // Une fenêtre passe dans les coins : l'alerte et la nouvelle restent
        function test_windowUnder() {
            corners.offline = true
            corners.memoryPaused = true
            corners.tell("Clé USB")
            corners.leftUnder = true
            corners.rightUnder = true
            verify(seen("offline") !== "")
            compare(seen("news"), "Clé USB")
            compare(seen("memory"), "")
            tryCompare(findChild(corners, "right"), "visible", false)
        }

        // Un long nom de fichier n'atteint pas la ligne
        function test_longNews() {
            corners.offline = true
            corners.tell("x".repeat(300))
            tryVerify(() => findChild(corners, "news").visible)
            verify(findChild(corners, "left").width <= corners.room + 1)
        }
    }
}
