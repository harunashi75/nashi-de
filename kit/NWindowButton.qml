import QtQuick

// Calme : en haut d'une fenêtre, un mot (« fermer », « menu ») ou, à
// défaut, un pictogramme au trait. Jamais de pastille ; l'encre monte
// au survol. « flat » : le bouton de menu des apps, écrit « menu ».
Item {
    id: button

    property url iconSource: ""
    property string text: ""
    property bool flat: false

    signal clicked()

    // Le hamburger (flat) devient le mot « menu »
    readonly property string shown: text !== "" ? text : flat ? qsTr("menu") : ""
    readonly property bool word: shown !== ""
    readonly property bool lit: mouse.containsMouse || activeFocus

    activeFocusOnTab: true
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()

    Accessible.role: Accessible.Button
    Accessible.name: shown
    Accessible.onPressAction: button.clicked()

    implicitWidth: word ? label.implicitWidth : WindowMetrics.TitleButtonSize
    implicitHeight: WindowMetrics.TitleButtonSize
    width: implicitWidth
    height: implicitHeight

    Text {
        id: label

        anchors.centerIn: parent
        visible: button.word
        text: button.shown
        color: button.lit ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.scaled(13)
        font.underline: button.activeFocus

        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    NIcon {
        anchors.centerIn: parent
        visible: !button.word
        source: button.iconSource
        tint: button.lit ? Theme.textColor : Theme.mutedTextColor
        size: WindowMetrics.TitleGlyphSize
        horizontalPadding: 0
        Accessible.ignored: true
    }

    MouseArea {
        id: mouse

        anchors.fill: parent
        anchors.margins: -6

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: button.clicked()
    }
}
