import QtQuick

// Rend cliquable le mot ou la rangée qui le porte, à la souris comme au
// clavier : Tab s'y arrête, Entrée ou Espace le déclenche, un trait dessous
// montre où l'on est, et le lecteur d'écran l'annonce.
//
//   Text {
//       text: qsTr("rattrape")
//       color: press.lit ? Theme.textColor : Theme.mutedTextColor
//       NPress { id: press; onClicked: window.unforget() }
//   }
Item {
    id: press

    // Ce que dit le lecteur d'écran : le texte du parent, sauf avis contraire
    property string name: parent?.text ?? ""
    property int role: Accessible.Button
    property bool checked: false
    // De quoi viser plus large que le mot
    property real reach: 6
    // Faux : le clavier seulement, un autre geste occupe déjà la souris
    property bool mouse: true
    property color ink: Theme.textColor

    readonly property alias hovered: hover.hovered
    readonly property bool lit: hovered || activeFocus

    signal clicked()

    anchors.fill: parent
    anchors.margins: -reach
    activeFocusOnTab: enabled

    Accessible.role: role
    Accessible.name: name
    Accessible.focusable: true
    Accessible.checkable: role === Accessible.RadioButton
    Accessible.checked: checked
    Accessible.onPressAction: press.clicked()

    Keys.onSpacePressed: event => { if (!event.isAutoRepeat) press.clicked() }
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) press.clicked() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) press.clicked() }

    HoverHandler {
        id: hover
        enabled: press.mouse && press.enabled
        cursorShape: Qt.PointingHandCursor
    }
    TapHandler {
        enabled: press.mouse && press.enabled
        onTapped: press.clicked()
    }

    Rectangle {
        x: press.reach
        y: parent.height - press.reach + 1
        width: parent.width - 2 * press.reach
        height: 2
        color: press.ink
        visible: press.activeFocus
    }
}
