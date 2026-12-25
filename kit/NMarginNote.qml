import QtQuick
import QtQuick.Window

// Un mot dans la marge : le moment ou le sujet de ce qui est à côté (« hier »,
// « images »). Quand la fenêtre n'a pas de marge, il se pose au-dessus ; ce
// qu'il annonce commence alors plus bas, à « room ».
//
//   NMarginNote { id: note; text: qsTr("hier") }
//   Item { y: note.room; … }
Text {
    readonly property bool aside: Window.window?.wideMargins ?? false
    readonly property real room: aside || text === "" ? 0 : implicitHeight + 10

    x: aside ? -implicitWidth - 40 : 0
    textFormat: Text.PlainText
    color: Theme.subtleTextColor
    font.pixelSize: Theme.fontSmall
}
