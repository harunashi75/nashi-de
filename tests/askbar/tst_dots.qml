import QtQuick
import QtTest
import NashiUI

// Les points des fenêtres sous la ligne : leur ordre, leurs groupes, le nom
// au survol, le clic et le clavier.
Item {
    id: root

    width: 700
    height: 100

    Component {
        id: dotsComponent

        WindowDots {
            anchors.horizontalCenter: parent.horizontalCenter
            width: implicitWidth
            height: 28
        }
    }

    SignalSpy { id: picked; signalName: "picked" }
    SignalSpy { id: moved; signalName: "moved" }
    SignalSpy { id: left; signalName: "leaveRequested" }

    TestCase {
        name: "WindowDots"
        when: windowShown

        property var dots: null

        function win(id, opened, more) {
            return Object.assign({ internalId: id, title: "Titre " + id, opened: opened, active: false,
                minimized: false, desktops: ["d1"] }, more ?? {})
        }

        function init() {
            mouseMove(root, 1, 99)
            dots = createTemporaryObject(dotsComponent, root)
            dots.spaceIds = ["d1"]
            dots.spaceNames = ["Un"]
            picked.target = dots
            picked.clear()
            moved.target = dots
            moved.clear()
            left.target = dots
            left.clear()
        }

        function test_nothingOpen() {
            compare(dots.count, 0)
            verify(!dots.visible)
        }

        // L'empilement change, pas la place des points
        function test_orderIsStable() {
            dots.windows = [win("a", 0), win("b", 1, { active: true })]
            const width = () => dots.implicitWidth
            tryVerify(() => width() === 17 * 2 + 13)
            compare(dots.lastActive, "b")
            dots.windows = [win("b", 1), win("a", 0, { active: true })]
            compare(dots.lastActive, "a")
            dots.takeFocus()
            compare(dots.cursor, 0)
        }

        // La ligne a le clavier : le trait reste où il reviendra
        function test_lastActiveStays() {
            dots.windows = [win("a", 0, { active: true }), win("b", 1)]
            dots.windows = [win("a", 0), win("b", 1)]
            compare(dots.lastActive, "a")
            dots.windows = [win("a", 0, { minimized: true }), win("b", 1)]
            compare(dots.lastActive, "")
        }

        function test_hoverAndClick() {
            dots.windows = [win("a", 0), win("b", 1)]
            tryCompare(dots, "implicitWidth", 34)
            mouseMove(dots, 25, 14)
            tryCompare(dots, "label", "Titre b")
            // Un titre qui change pendant le survol
            dots.windows = [win("a", 0), win("b", 1, { title: "Autre" })]
            compare(dots.label, "Autre")
            // Jusqu'au bord de l'écran
            mouseClick(dots, 25, 27)
            compare(picked.count, 1)
            compare(picked.signalArguments[0][0], "b")
            dots.windows = [win("a", 0)]
            compare(dots.label, "")
        }

        // Un groupe par espace ; un espace vide ne se voit que si l'on y est
        function test_groups() {
            dots.spaceIds = ["d1", "d2", "d3"]
            dots.spaceNames = ["Un", "Deux", "Trois"]
            dots.windows = [win("a", 0, { desktops: ["d2"] }), win("b", 1), win("c", 2, { desktops: [] })]
            compare(dots.count, 3)
            tryCompare(dots, "implicitWidth", 17 * 3 + 19)
            dots.takeFocus()
            keyClick(Qt.Key_Left)
            compare(dots.label, "Titre a · Deux")
            dots.currentSpace = 2
            compare(dots.count, 3)
            dots.windows = [win("a", 0, { desktops: ["d2"] }), win("b", 1)]
            compare(dots.count, 3)
        }

        function test_keyboard() {
            dots.windows = [win("a", 0), win("b", 1), win("c", 2, { minimized: true })]
            dots.takeFocus()
            keyClick(Qt.Key_Right)
            compare(dots.label, "Titre b")
            keyClick(Qt.Key_Return)
            compare(picked.signalArguments[0][0], "b")
            keyClick(Qt.Key_V)
            compare(left.signalArguments[0][0], "v")
            keyClick(Qt.Key_Escape)
            compare(left.signalArguments[1][0], "")
        }

        function drag(from, to) {
            mousePress(dots, from, 14)
            for (let i = 1; i <= 6; ++i)
                mouseMove(dots, from + (to - from) * i / 6, 14, 10, Qt.LeftButton)
        }

        // Glisser un point vers l'autre groupe, puis au bout de tous
        function test_dragToAnotherSpace() {
            dots.spaceIds = ["d1", "d2"]
            dots.spaceNames = ["Un", "Deux"]
            dots.windows = [win("a", 0), win("b", 1), win("c", 2, { desktops: ["d2"] })]
            tryCompare(dots, "implicitWidth", 17 * 3 + 19)
            drag(8, 62)
            compare(dots.label, "Titre a → Deux")
            mouseRelease(dots, 62, 14)
            compare(moved.count, 1)
            compare(moved.signalArguments[0][0], "a")
            compare(moved.signalArguments[0][1], "d2")
            compare(picked.count, 0)
            compare(dots.dragged, "")

            drag(8, 110)
            verify(dots.label.startsWith("Titre a → "))
            mouseRelease(dots, 110, 14)
            compare(moved.signalArguments[1][1], "")

            // Reposé dans son groupe : rien
            drag(8, 24)
            mouseRelease(dots, 24, 14)
            compare(moved.count, 2)
        }

        function test_manyWindowsFit() {
            const many = []
            for (let i = 0; i < 60; ++i)
                many.push(win("w" + i, i))
            dots.windows = many
            tryVerify(() => dots.implicitWidth <= Calme.lineWidth)
        }
    }
}
