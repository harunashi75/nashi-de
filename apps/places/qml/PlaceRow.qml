pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Une rangée de Lieux (design/calme/apps.html, .row) : le nom à gauche,
// ce que c'est à droite, en pâle. Au survol, l'info laisse la place aux
// verbes de la chose. Un lieu (dossier, clé, disque) a un nom plus grand.
Item {
    id: row

    property string name
    property string info
    property bool place: false
    property var verbs: []
    property bool selected: false
    property bool current: false
    property bool dimmed: false
    // -1 : rien en cours ; sinon 0…1, un trait de lumière sous la rangée
    property real progress: -1
    property bool renaming: false
    // La place d'une vignette avant le nom, et l'image quand c'en est une
    property bool gutter: false
    property bool picture: false
    property var preview
    readonly property int nameOffset: gutter ? 48 : 0

    readonly property bool hovered: hover.hovered

    // Clic sur le nom (ou double-clic n'importe où) : ouvrir ou entrer
    signal opened()
    // Clic ailleurs dans la rangée, avec ses touches (Ctrl, Maj)
    signal picked(int modifiers)
    signal verb(string word)
    signal menuRequested(real x, real y)
    signal dragRequested()
    signal renamed(string name)
    signal renameCancelled()

    implicitHeight: place ? 50 : 44
    opacity: dimmed ? 0.45 : 1

    HoverHandler {
        id: hover
        cursorShape: Qt.ArrowCursor
    }

    // La sélection : un voile doux, comme partout en Calme
    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: -8
        anchors.rightMargin: -8
        radius: Theme.radiusSmall
        color: row.selected ? Theme.accentSofterColor : row.current ? Theme.veilColor : "transparent"

        Behavior on color {
            ColorAnimation { duration: Theme.motionFast }
        }
    }

    // Sans attendre un éventuel double-clic : le nom ouvre tout de suite
    TapHandler {
        id: tap

        acceptedButtons: Qt.LeftButton
        onTapped: (eventPoint, button) => {
            if (tap.tapCount === 2) {
                row.opened()
                return
            }
            const at = label.mapFromItem(row, eventPoint.position.x, eventPoint.position.y)
            const onName = label.visible && at.x >= 0 && at.x <= label.width && at.y >= -6 && at.y <= label.height + 6
            // La vignette ouvre, comme le nom
            const onPicture = frame.visible && frame.contains(frame.mapFromItem(row, eventPoint.position.x, eventPoint.position.y))
            if ((onName || onPicture) && tap.point.modifiers === Qt.NoModifier)
                row.opened()
            else
                row.picked(tap.point.modifiers)
        }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: eventPoint => row.menuRequested(eventPoint.position.x, eventPoint.position.y)
    }
    DragHandler {
        target: null
        enabled: !row.renaming
        dragThreshold: 12
        onActiveChanged: if (active) row.dragRequested()
    }

    Item {
        id: content

        anchors.fill: parent
        // Au survol, la rangée avance d'un pas
        anchors.leftMargin: row.hovered && !row.renaming ? 8 : 0

        Behavior on anchors.leftMargin {
            NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic }
        }

        Item {
            id: frame

            anchors.verticalCenter: parent.verticalCenter
            width: 36
            height: 36
            visible: row.picture

            // Rien n'est créé pour les autres rangées
            Loader {
                anchors.fill: parent
                active: row.picture

                sourceComponent: Item {
                    Rectangle {
                        anchors.fill: parent
                        visible: !thumbnail.hasImage
                        radius: Theme.radiusSmall
                        color: Theme.veilColor
                    }
                    FileThumbnail {
                        id: thumbnail

                        anchors.fill: parent
                        image: row.preview
                    }
                }
            }

            HoverHandler {
                enabled: row.picture
                cursorShape: Qt.PointingHandCursor
            }
        }

        Text {
            id: label

            anchors.left: parent.left
            anchors.leftMargin: row.nameOffset
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, parent.width - row.nameOffset - (row.hovered ? words.width : info.width) - 30)
            visible: !row.renaming
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            text: row.name
            color: Theme.textColor
            font.pixelSize: row.place ? 17 : Theme.fontBody + 1
            font.weight: row.place ? Font.Light : Font.Normal

            HoverHandler { cursorShape: Qt.PointingHandCursor }
        }

        NTextField {
            id: field

            anchors.left: parent.left
            anchors.leftMargin: row.nameOffset
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(420, parent.width - row.nameOffset - 40)
            visible: row.renaming
            Accessible.name: qsTr("Nouveau nom")
            onAccepted: row.renamed(text)
            Keys.onEscapePressed: row.renameCancelled()
            onActiveFocusChanged: if (!activeFocus && row.renaming) row.renameCancelled()
        }

        Text {
            id: info

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: !row.hovered || row.renaming || row.verbs.length === 0
            textFormat: Text.PlainText
            text: row.info
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall + 1
        }

        Row {
            id: words

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: row.hovered && !row.renaming && row.verbs.length > 0
            spacing: 16

            Repeater {
                model: row.verbs

                delegate: AbstractButton {
                    id: word

                    required property string modelData

                    padding: 2
                    focusPolicy: Qt.NoFocus
                    Accessible.name: modelData
                    onClicked: row.verb(modelData)

                    contentItem: Text {
                        text: word.modelData
                        color: word.hovered ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall + 1

                        Behavior on color {
                            ColorAnimation { duration: Theme.motionFast }
                        }
                    }
                    background: null
                }
            }
        }
    }

    // Le trait sous chaque rangée, et la lumière d'une opération en cours
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.lineColor
    }
    Rectangle {
        anchors.bottom: parent.bottom
        visible: row.progress >= 0
        width: parent.width * Math.max(0, Math.min(1, row.progress))
        height: 1
        color: Theme.accentColor

        Behavior on width {
            NumberAnimation { duration: Theme.motionNormal }
        }
    }

    onRenamingChanged: {
        if (renaming) {
            field.text = name
            field.forceActiveFocus()
            // Le nom sans son extension, comme partout
            const dot = name.lastIndexOf(".")
            field.select(0, dot > 0 ? dot : name.length)
        }
    }
}
