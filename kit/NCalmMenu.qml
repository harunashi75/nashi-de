import QtQuick

// Un mot dans un coin de l'écran (« alimentation », « Haru · Nashi ») qui
// ouvre, au-dessus de lui, une courte liste de mots. Les actions lourdes se
// confirment en maintenant : un trait se dessine sous le mot.
// Connexion et verrouillage. Ne dépend que de QtQuick.
//
// entries : [{ id, text, selected, hold, heading }] ; « heading » : un
// intitulé qu'on ne choisit pas.
Item {
    id: menu

    property string label: ""
    property var entries: []
    property bool open: false
    property bool alignRight: false
    property string hint: ""

    property color ink: "#ecebe8"
    property color soft: "#9d9b95"
    property color faint: "#807e79"
    property string fontFamily: "Ubuntu"
    property real textSize: 14

    // Le mot du coin est touché : le parent ouvre ce menu et ferme les autres
    signal toggled()
    signal chosen(string id)

    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight

    Text {
        id: button

        text: menu.label
        color: menu.open || buttonMouse.containsMouse || activeFocus ? menu.ink : menu.faint
        font { family: menu.fontFamily; pixelSize: menu.textSize }
        activeFocusOnTab: true
        Accessible.role: Accessible.ButtonMenu
        Accessible.name: text
        Accessible.onPressAction: menu.toggled()
        Keys.onSpacePressed: menu.toggled()
        Keys.onReturnPressed: menu.toggled()
        Behavior on color { ColorAnimation { duration: 200 } }

        MouseArea {
            id: buttonMouse
            anchors.fill: parent
            anchors.margins: -8
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: menu.toggled()
        }
    }

    Column {
        id: list

        anchors.bottom: button.top
        anchors.bottomMargin: 16
        anchors.left: menu.alignRight ? undefined : button.left
        anchors.right: menu.alignRight ? button.right : undefined
        spacing: 6
        opacity: menu.open ? 1 : 0
        visible: opacity > 0
        transform: Translate { y: menu.open ? 0 : 4; Behavior on y { NumberAnimation { duration: 250 } } }
        Behavior on opacity { NumberAnimation { duration: 250 } }

        Repeater {
            model: menu.entries

            Item {
                id: entry

                required property var modelData
                readonly property bool heading: modelData.heading === true
                readonly property bool hold: modelData.hold === true
                property real held: 0
                activeFocusOnTab: menu.open && !heading

                anchors.right: menu.alignRight ? parent.right : undefined
                implicitWidth: entryText.implicitWidth
                implicitHeight: entryText.implicitHeight + (heading ? 4 : 0)
                width: implicitWidth
                height: implicitHeight

                Text {
                    id: entryText

                    anchors.bottom: parent.bottom
                    text: entry.modelData.text
                    color: entry.heading ? menu.faint
                         : entry.modelData.selected === true || entryMouse.containsMouse || entry.activeFocus ? menu.ink : menu.soft
                    font { family: menu.fontFamily; pixelSize: menu.textSize * 1.08; underline: entry.activeFocus && entry.held === 0 }
                    Accessible.role: entry.heading ? Accessible.StaticText : Accessible.MenuItem
                    Accessible.name: text
                    Accessible.onPressAction: if (!entry.heading) menu.chosen(entry.modelData.id)
                }

                Keys.onPressed: event => {
                    if (![Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter].includes(event.key))
                        return
                    event.accepted = true
                    if (event.isAutoRepeat)
                        return
                    if (entry.hold) {
                        holding.restart()
                        return
                    }
                    // Choisir peut redessiner la liste : le mot du coin garde
                    // le clavier
                    const id = entry.modelData.id
                    button.forceActiveFocus(Qt.TabFocusReason)
                    menu.chosen(id)
                }
                Keys.onReleased: event => {
                    if (entry.hold && !event.isAutoRepeat
                            && [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter].includes(event.key)) {
                        holding.stop()
                        entry.held = 0
                    }
                }
                onActiveFocusChanged: if (!activeFocus && holding.running) { holding.stop(); entry.held = 0 }

                // Maintenir pour confirmer
                Rectangle {
                    visible: entry.hold
                    anchors { left: parent.left; top: parent.bottom; topMargin: 2 }
                    width: parent.width * entry.held
                    height: 1
                    color: menu.ink
                }
                NumberAnimation {
                    id: holding
                    target: entry
                    property: "held"
                    from: 0
                    to: 1
                    duration: 1100
                    onFinished: {
                        if (entry.held >= 1) {
                            entry.held = 0
                            menu.chosen(entry.modelData.id)
                        }
                    }
                }

                MouseArea {
                    id: entryMouse
                    anchors.fill: parent
                    anchors.margins: -4
                    enabled: !entry.heading && menu.open
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onPressed: if (entry.hold) holding.restart()
                    onReleased: if (entry.hold) { holding.stop(); entry.held = 0 }
                    onExited: if (entry.hold) { holding.stop(); entry.held = 0 }
                    onClicked: if (!entry.hold) menu.chosen(entry.modelData.id)
                }
            }
        }

        Text {
            anchors.right: menu.alignRight ? parent.right : undefined
            visible: menu.hint !== ""
            topPadding: 4
            text: menu.hint
            color: menu.faint
            font { family: menu.fontFamily; pixelSize: menu.textSize * 0.92 }
        }
    }
}
