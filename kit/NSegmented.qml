import QtQuick

// Quelques choix exclusifs côte à côte, en Calme : des mots, le choisi à
// l'encre et souligné d'un trait de lumière qui glisse.
//
//   NSegmented {
//       options: [
//           { value: "auto", text: "Auto", icon: "..." },
//           { value: "light", text: "Clair" }
//       ]
//       current: ThemeManager.mode
//       onActivated: (value) => ThemeManager.mode = value
//   }
Rectangle {
    id: control

    property var options: []
    property string current: ""

    signal activated(string value)

    readonly property int currentIndex: {
        for (let i = 0; i < options.length; ++i) {
            if (options[i].value === current)
                return i
        }
        return -1
    }

    readonly property real segmentWidth:
        options.length > 0 ? (width - 8) / options.length : 0

    implicitWidth: 330
    implicitHeight: 42

    // Un seul arrêt de Tab pour tout le groupe ; flèches pour changer
    activeFocusOnTab: true
    Accessible.role: Accessible.Grouping

    function step(delta) {
        if (options.length === 0)
            return
        const next = (Math.max(currentIndex, 0) + delta + options.length)
            % options.length
        activated(options[next].value)
    }

    Keys.onLeftPressed: step(-1)
    Keys.onRightPressed: step(1)

    radius: 0
    color: "transparent"
    border.width: 0

    // Le trait sous le choix courant
    Rectangle {
        visible: control.currentIndex >= 0

        x: 4 + control.currentIndex * control.segmentWidth + control.segmentWidth * 0.2
        y: control.height - 9
        width: control.segmentWidth * 0.6
        height: 1

        color: control.activeFocus ? Theme.textColor : Theme.accentTextColor

        Behavior on x {
            NumberAnimation {
                duration: Theme.motionNormal
                easing.type: Easing.OutCubic
            }
        }
    }

    Row {
        x: 4
        y: 4

        Repeater {
            model: control.options

            delegate: Item {
                id: segment

                required property var modelData
                required property int index

                readonly property bool selected:
                    index === control.currentIndex

                width: control.segmentWidth
                height: control.height - 8

                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.text
                Accessible.checkable: true
                Accessible.checked: selected
                Accessible.onPressAction: control.activated(modelData.value)

                Row {
                    anchors.centerIn: parent
                    spacing: 7

                    NIcon {
                        anchors.verticalCenter: parent.verticalCenter

                        visible: (segment.modelData.icon || "") !== ""
                        name: segment.modelData.icon || ""
                        tint: segment.selected
                            ? Theme.textColor
                            : Theme.mutedTextColor
                        size: 15
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter

                        text: segment.modelData.text
                        color: segment.selected
                            ? Theme.textColor
                            : Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(14)
                    }
                }

                MouseArea {
                    anchors.fill: parent

                    cursorShape: Qt.PointingHandCursor

                    onClicked: control.activated(segment.modelData.value)
                }
            }
        }
    }
}
