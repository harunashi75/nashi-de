pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiEditor

// Clic droit sur une ligne : « ligne N », puis ses verbes
Popup {
    id: menu

    required property EditorView view
    property int line: 0
    property var words: []

    function show(line, x, y, source) {
        this.line = line
        const w = []
        const selected = view && view.editor.selectedText !== ""
        if (selected)
            w.push(qsTr("copie"), qsTr("coupe"))
        w.push(qsTr("copie la ligne"))
        if (view && view.canComment)
            w.push(qsTr("commente"))
        w.push(qsTr("colle"))
        words = w
        const at = source.mapToItem(parent, x, y)
        this.x = Math.min(at.x, parent.width - width - 8)
        this.y = Math.min(at.y, parent.height - implicitHeight - 8)
        open()
    }

    function act(word) {
        close()
        const v = view
        if (!v)
            return
        switch (word) {
        case qsTr("copie"): v.editor.copy(); break
        case qsTr("coupe"): v.editor.cut(); break
        case qsTr("copie la ligne"): v.copyLine(line); break
        case qsTr("commente"): v.commentLine(line); break
        case qsTr("colle"): v.editor.paste(); break
        }
        v.focusText()
    }

    width: 200
    padding: 8
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.lineColor
    }

    contentItem: Column {
        spacing: 0

        Text {
            width: parent.width
            leftPadding: 8
            rightPadding: 8
            bottomPadding: 6
            text: qsTr("ligne %1").arg(menu.line)
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }

        Repeater {
            model: menu.words

            delegate: NMenuItem {
                required property string modelData

                width: parent.width
                text: modelData
                onClicked: menu.act(modelData)
            }
        }
    }
}
