pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiCalculator

NWindow {
    id: window

    required property var calculator

    // La scène Orbite, ou le clavier de touches
    property bool classic: false
    onClassicChanged: classic ? main.forceActiveFocus() : orbit.forceActiveFocus()

    // Disposition de la maquette : 4 colonnes, 6 rangées
    readonly property var keys: [
        { label: "AC", key: "C", kind: "utility", name: qsTr("Tout effacer") },
        { label: "(", key: "(", kind: "utility" },
        { label: ")", key: ")", kind: "utility" },
        { label: "⌫", key: "⌫", kind: "utility", name: qsTr("Effacer le dernier caractère") },
        { label: "±", key: "±", kind: "utility", name: qsTr("Changer le signe") },
        { label: "%", key: "%", kind: "utility" },
        { label: "÷", key: "/", kind: "op" },
        { label: "×", key: "*", kind: "op" },
        { label: "7", key: "7" }, { label: "8", key: "8" }, { label: "9", key: "9" },
        { label: "−", key: "-", kind: "op" },
        { label: "4", key: "4" }, { label: "5", key: "5" }, { label: "6", key: "6" },
        { label: "+", key: "+", kind: "op" },
        { label: "1", key: "1" }, { label: "2", key: "2" }, { label: "3", key: "3" },
        { label: "=", key: "=", kind: "primary", rows: 2 },
        { label: "0", key: "0", columns: 2 },
        { label: Qt.locale().decimalPoint, key: ".", name: qsTr("Virgule") }
    ]

    function toggleHistory(button) {
        if (historyPopup.visible) {
            historyPopup.close()
            return
        }
        historyPopup.parent = button
        historyPopup.x = button.width - historyPopup.width
        historyPopup.y = button.height + 8
        historyPopup.open()
    }

    title: "Nashi Calculator"
    iconSource: "qrc:/nashi/icons/org.nashi.Calculator.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-calculator.svg"
    width: 820
    height: 640
    minimumWidth: 420
    minimumHeight: 450
    visible: true

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Calculator")
            onClicked: window.toggleHistory(menuButton)
        }
    ]

    OrbitView {
        id: orbit

        anchors.fill: parent
        visible: !window.classic
        calculator: window.calculator
    }

    Popup {
        id: historyPopup

        width: WindowMetrics.MenuWidth + 20
        height: Math.min(implicitHeight, window.height - 90)
        margins: 8
        padding: 10
        focus: true
        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.withAlpha(Theme.textColor, 0.12)
        }

        contentItem: ColumnLayout {
            spacing: 8

            Text {
                text: qsTr("Historique")
                color: Theme.textColor
                font.pixelSize: 15
                font.bold: true
            }

            Text {
                visible: historyList.count === 0
                text: qsTr("Aucun calcul récent")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            ListView {
                id: historyList

                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitHeight: contentHeight
                clip: true
                spacing: 5
                boundsBehavior: Flickable.StopAtBounds
                model: window.calculator.history
                ScrollBar.vertical: NScrollBar {}

                delegate: ItemDelegate {
                    id: entry

                    required property var modelData
                    required property int index

                    width: historyList.width
                    padding: 10

                    contentItem: Column {
                        spacing: 4

                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignRight
                            wrapMode: Text.WrapAnywhere
                            text: window.calculator.pretty(entry.modelData.expression) + " ="
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignRight
                            wrapMode: Text.WrapAnywhere
                            text: window.calculator.pretty(entry.modelData.result)
                            color: Theme.textColor
                            font.pixelSize: Theme.fontBody
                            font.bold: true
                        }
                    }

                    background: Rectangle {
                        radius: Theme.radiusMenuItem
                        color: entry.hovered ? Theme.veilHoverColor : Theme.veilColor
                        border.width: entry.visualFocus ? 2 : 0
                        border.color: Theme.accentTextColor
                    }

                    onClicked: {
                        window.calculator.recall(index)
                        historyPopup.close()
                    }
                }
            }

            NButton {
                Layout.fillWidth: true
                enabled: historyList.count > 0
                text: qsTr("Effacer l’historique")
                onClicked: window.calculator.clearHistory()
            }
        }
    }

    ColumnLayout {
        id: main

        anchors {
            top: parent.top
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            topMargin: WindowMetrics.ContentTopMargin
            bottomMargin: window.contentMargin
        }
        width: Math.min(480, parent.width - 2 * window.contentMargin)
        spacing: 10
        visible: window.classic
        Keys.onPressed: event => {
            if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
                return
            let key = event.text.toUpperCase()
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                key = "="
            else if (event.key === Qt.Key_Backspace)
                key = "⌫"
            else if (event.key === Qt.Key_Delete || event.key === Qt.Key_Escape)
                key = "C"
            else if (key === ",")
                key = "."
            if (key.length === 1 && "0123456789.()+-*/%=C⌫".includes(key)) {
                window.calculator.press(key)
                event.accepted = true
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                leftPadding: 5
                text: qsTr("Standard")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            NButton {
                id: historyButton
                implicitHeight: 32
                text: "◷ " + qsTr("Historique")
                onClicked: window.toggleHistory(historyButton)
            }
        }

        // Écran
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 110
            radius: 24
            color: Theme.veilColor

            Column {
                anchors {
                    left: parent.left
                    right: parent.right
                    bottom: parent.bottom
                    leftMargin: 20
                    rightMargin: 20
                    bottomMargin: 14
                }
                spacing: 4

                Text {
                    width: parent.width
                    height: 20
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideLeft
                    text: window.calculator.previous
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody
                }

                // Rétrécit, puis coupe à gauche les très longues saisies
                Text {
                    width: parent.width
                    height: 52
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignBottom
                    text: window.calculator.display
                    color: Theme.textColor
                    font.pixelSize: 44
                    font.letterSpacing: -1.5
                    font.features: ({ tnum: 1 })
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 20
                    elide: Text.ElideLeft
                    Accessible.name: text
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 4
            columnSpacing: 7
            rowSpacing: 7
            uniformCellWidths: true
            uniformCellHeights: true

            Repeater {
                model: window.keys

                delegate: CalcKey {
                    required property var modelData

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 1
                    Layout.columnSpan: modelData.columns || 1
                    Layout.rowSpan: modelData.rows || 1
                    text: modelData.label
                    kind: modelData.kind || "digit"
                    Accessible.name: modelData.name || modelData.label
                    onClicked: window.calculator.press(modelData.key)
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: window.height >= 500
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Clavier numérique · Entrée pour calculer")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
        }
    }
}
