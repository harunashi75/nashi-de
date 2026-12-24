import QtQuick
import QtTest
import NashiKit

// Ce qui se clique se fait aussi au clavier : NPress, et la page qui défile
// jusqu'à l'élément où mène Tab
Item {
    id: root

    width: 400
    height: 300

    property int clicks: 0

    Column {
        Text { id: first; text: "un"; NPress { id: firstPress; onClicked: root.clicks += 1 } }
        Text { text: "éteint"; NPress { id: offPress; enabled: false; onClicked: root.clicks += 1 } }
        Text { text: "trois"; NPress { id: lastPress; mouse: false; onClicked: root.clicks += 1 } }
    }

    Component {
        id: pageComponent

        NWindow {
            visible: true
            width: 500
            height: 400
            property alias view: view
            property alias far: far

            Flickable {
                id: view
                anchors.fill: parent
                contentHeight: 2000
                Text { id: farText; y: 1500; text: "loin"; NPress { id: far } }
            }
        }
    }

    TestCase {
        name: "Press"
        when: windowShown

        function init() {
            root.clicks = 0
            firstPress.focus = false
        }

        function test_mouse_and_keys() {
            mouseClick(first)
            compare(root.clicks, 1)
            firstPress.forceActiveFocus(Qt.TabFocusReason)
            verify(firstPress.lit)
            keyClick(Qt.Key_Return)
            keyClick(Qt.Key_Space)
            compare(root.clicks, 3)
            compare(firstPress.name, "un")
        }

        // Tab saute ce qui est éteint
        function test_tab_order() {
            firstPress.forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Tab)
            verify(lastPress.activeFocus)
            mouseClick(lastPress)
            compare(root.clicks, 0)
        }

        function test_within() {
            verify(Theme.within(firstPress, root))
            verify(!Theme.within(root, firstPress))
            verify(!Theme.within(null, root))
        }

        function test_page_follows_focus() {
            const page = createTemporaryObject(pageComponent, root)
            verify(page)
            tryVerify(() => page.active && page.view.height > 0)
            compare(page.view.contentY, 0)
            page.far.forceActiveFocus(Qt.TabFocusReason)
            verify(page.view.contentY > 1000)
        }
    }
}
