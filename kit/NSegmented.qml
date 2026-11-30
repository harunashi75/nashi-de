import QtQuick

// Sélecteur segmenté : quelques choix exclusifs côte à côte, le choix
// courant surligné par une pastille qui glisse.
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

    radius: 15

    color: Theme.panelCardColor
    border.width: 1
    border.color: Theme.hairlineColor

    // Pastille du choix courant
    Rectangle {
        visible: control.currentIndex >= 0

        x: 4 + control.currentIndex * control.segmentWidth
        y: 4
        width: control.segmentWidth
        height: control.height - 8

        radius: 11

        color: Theme.strongGlassColor
        border.width: 1
        border.color: Qt.rgba(Theme.accentColor.r, Theme.accentColor.g,
                              Theme.accentColor.b, 0.45)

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

                Row {
                    anchors.centerIn: parent
                    spacing: 7

                    NIcon {
                        anchors.verticalCenter: parent.verticalCenter

                        visible: (segment.modelData.icon || "") !== ""
                        name: segment.modelData.icon || ""
                        tint: segment.selected
                            ? Theme.accentColor
                            : Theme.mutedTextColor
                        size: 15
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter

                        text: segment.modelData.text
                        color: segment.selected
                            ? Theme.textColor
                            : Theme.mutedTextColor
                        font.pixelSize: 13
                        font.weight: segment.selected
                            ? Font.DemiBold
                            : Font.Normal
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
