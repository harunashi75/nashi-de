import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Calculatrice rapide (bulle au-dessus du dock, comme la maquette).
Rectangle {
    id: root

    property color textColor: "#33253c"
    property color mutedColor: "#705e76"
    property color accentColor: "#d66fa2"
    property color glassColor: Qt.rgba(1, 1, 1, 0.94)
    property color borderColor: Qt.rgba(1, 1, 1, 0.9)
    property color hairlineColor: Qt.rgba(0.47, 0.33, 0.55, 0.14)
    property bool dark: false

    implicitWidth: 280
    implicitHeight: column.implicitHeight + 36

    radius: 30
    color: glassColor

    border.color: borderColor
    border.width: 1

    property string expression: ""
    property string result: "0"

    // ------------------------------------------------------------
    // Évaluation sûre (pas d'eval) : + - × / et parenthèses
    // ------------------------------------------------------------

    function evaluate(text) {
        const src = text.replace(/×/g, "*").replace(/÷/g, "/")
        let pos = 0

        function peek() { return src[pos] }

        function number() {
            let start = pos
            while (pos < src.length && /[0-9.]/.test(src[pos])) pos++
            if (start === pos) throw new Error("nombre attendu")
            return parseFloat(src.slice(start, pos))
        }

        function factor() {
            if (peek() === "-") { pos++; return -factor() }
            if (peek() === "+") { pos++; return factor() }
            if (peek() === "(") {
                pos++
                const v = expr()
                if (peek() !== ")") throw new Error("parenthèse")
                pos++
                return v
            }
            return number()
        }

        function term() {
            let v = factor()
            while (peek() === "*" || peek() === "/") {
                const op = src[pos++]
                const r = factor()
                if (op === "*") v *= r
                else {
                    if (r === 0) throw new Error("division par zéro")
                    v /= r
                }
            }
            return v
        }

        function expr() {
            let v = term()
            while (peek() === "+" || peek() === "-") {
                const op = src[pos++]
                const r = term()
                v = op === "+" ? v + r : v - r
            }
            return v
        }

        const value = expr()
        if (pos !== src.length) throw new Error("syntaxe")
        return value
    }

    function press(key) {
        if (key === "C") {
            expression = ""
            result = "0"
            return
        }

        if (key === "⌫") {
            expression = expression.slice(0, -1)
            result = expression === "" ? "0" : expression
            return
        }

        if (key === "=") {
            if (expression === "")
                return

            try {
                const v = evaluate(expression)
                const text = String(Math.round(v * 1e10) / 1e10)
                result = text
                expression = text
            } catch (e) {
                result = "Erreur"
                expression = ""
            }
            return
        }

        expression += key
        result = expression
    }

    ColumnLayout {
        id: column

        anchors.fill: parent
        anchors.margins: 18

        spacing: 12

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 62

            radius: 20

            color: root.dark
                ? Qt.rgba(1, 1, 1, 0.07)
                : Qt.rgba(1, 1, 1, 0.75)

            border.color: root.hairlineColor
            border.width: 1

            Text {
                anchors.right: parent.right
                anchors.rightMargin: 18
                anchors.verticalCenter: parent.verticalCenter

                width: parent.width - 36
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideLeft

                text: root.result

                color: root.textColor
                font.pixelSize: 30
                font.weight: Font.DemiBold
            }
        }

        GridLayout {
            Layout.fillWidth: true

            columns: 4
            columnSpacing: 8
            rowSpacing: 8

            Repeater {
                model: [
                    "C", "(", ")", "÷",
                    "7", "8", "9", "×",
                    "4", "5", "6", "-",
                    "1", "2", "3", "+",
                    "0", ".", "⌫", "="
                ]

                delegate: Rectangle {
                    id: key

                    required property string modelData

                    readonly property bool isEquals: modelData === "="
                    readonly property bool isOperator:
                        "÷×-+".indexOf(modelData) >= 0

                    Layout.fillWidth: true
                    Layout.preferredHeight: 44

                    radius: 16

                    color: isEquals
                        ? root.accentColor
                        : keyMouse.containsMouse
                            ? (root.dark
                                ? Qt.rgba(1, 1, 1, 0.14)
                                : Qt.rgba(1, 1, 1, 0.98))
                            : (root.dark
                                ? Qt.rgba(1, 1, 1, 0.07)
                                : Qt.rgba(1, 1, 1, 0.65))

                    border.color: root.hairlineColor
                    border.width: isEquals ? 0 : 1

                    scale: keyMouse.pressed ? 0.94 : 1.0

                    Behavior on scale {
                        NumberAnimation {
                            duration: 90 * Theme.motionScale
                        }
                    }

                    Text {
                        anchors.centerIn: parent

                        text: key.modelData

                        color: key.isEquals
                            ? "white"
                            : key.isOperator || key.modelData === "C"
                                ? root.accentColor
                                : root.textColor

                        font.pixelSize: 17
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: keyMouse

                        anchors.fill: parent

                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: root.press(key.modelData)
                    }
                }
            }
        }
    }
}
