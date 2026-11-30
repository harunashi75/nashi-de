import QtQuick
import QtQuick.Window

// Fenêtre d'app Nashi (maquette : .window + .win-bar).
//
// Sans décoration KWin : NWindow dessine sa propre barre de titre
// (54 px, titre à gauche, boutons — □ × à droite), ses coins arrondis
// et un liseré d'accent quand elle est active. Glisser la barre
// déplace la fenêtre, double-clic l'agrandit, les bords la
// redimensionnent (via le compositeur : startSystemMove/Resize).
//
//   NWindow {
//       title: "Réglages"
//       iconName: "preferences-system-symbolic"
//       Item { anchors.fill: parent … }   // contenu sous la barre
//   }
Window {
    id: win

    property string iconName: ""

    // Contenu : sous la barre de titre
    default property alias content: body.data

    // Éléments en plus dans la barre, avant les boutons
    property alias headerItems: extraRow.data

    readonly property bool maximized:
        visibility === Window.Maximized
        || visibility === Window.FullScreen

    readonly property int cornerRadius: maximized ? 0 : Theme.radiusLarge
    readonly property int headerHeight: 54

    function toggleMaximized() {
        if (maximized)
            showNormal()
        else
            showMaximized()
    }

    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    minimumWidth: 480
    minimumHeight: 320

    Rectangle {
        id: frame

        anchors.fill: parent

        radius: win.cornerRadius
        color: Theme.windowColor

        // Voile d'accent en haut (maquette : surface-tint -> glass)
        Rectangle {
            anchors.fill: parent
            radius: parent.radius

            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.surfaceTintColor }
                GradientStop { position: 0.55; color: "transparent" }
            }
        }

        // ========================================================
        // Barre de titre
        // ========================================================

        Item {
            id: header

            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
            }
            height: win.headerHeight

            DragHandler {
                target: null
                grabPermissions: PointerHandler.CanTakeOverFromAnything

                onActiveChanged: {
                    if (active)
                        win.startSystemMove()
                }
            }

            TapHandler {
                onDoubleTapped: win.toggleMaximized()
            }

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 19
                anchors.verticalCenter: parent.verticalCenter

                spacing: 9

                NIcon {
                    anchors.verticalCenter: parent.verticalCenter

                    visible: win.iconName !== ""
                    name: win.iconName
                    tint: Theme.accentColor
                    size: 17
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter

                    text: win.title
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }
            }

            Row {
                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter

                spacing: 6

                Row {
                    id: extraRow

                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6
                }

                NWindowButton {
                    glyph: "—"
                    onClicked: win.showMinimized()
                }

                NWindowButton {
                    glyph: win.maximized ? "❐" : "□"
                    onClicked: win.toggleMaximized()
                }

                NWindowButton {
                    glyph: "×"
                    danger: true
                    onClicked: win.close()
                }
            }
        }

        // ========================================================
        // Contenu
        // ========================================================

        Item {
            id: body

            anchors {
                left: parent.left
                right: parent.right
                top: header.bottom
                bottom: parent.bottom
            }
        }

        // Liseré : accent quand la fenêtre est active (maquette :
        // .window.active), discret sinon. Par-dessus le contenu.
        Rectangle {
            anchors.fill: parent

            radius: parent.radius
            color: "transparent"

            border.width: win.active && !win.maximized ? 2 : 1
            border.color: win.active
                ? Qt.rgba(Theme.accentColor.r, Theme.accentColor.g,
                          Theme.accentColor.b, 0.55)
                : Theme.hairlineColor

            Behavior on border.color {
                ColorAnimation {
                    duration: Theme.motionFast
                }
            }
        }
    }

    // ============================================================
    // Poignées de redimensionnement (bords et coins)
    // ============================================================

    component ResizeHandle: MouseArea {
        property int edges: 0

        enabled: !win.maximized
        hoverEnabled: true

        cursorShape: {
            const h = edges & (Qt.LeftEdge | Qt.RightEdge)
            const v = edges & (Qt.TopEdge | Qt.BottomEdge)

            if (h && v) {
                return edges === (Qt.LeftEdge | Qt.TopEdge)
                    || edges === (Qt.RightEdge | Qt.BottomEdge)
                    ? Qt.SizeFDiagCursor
                    : Qt.SizeBDiagCursor
            }

            return h ? Qt.SizeHorCursor : Qt.SizeVerCursor
        }

        onPressed: win.startSystemResize(edges)
    }

    readonly property int edgeSize: 6
    readonly property int cornerSize: 16

    ResizeHandle {
        edges: Qt.LeftEdge
        x: 0; y: win.cornerSize
        width: win.edgeSize; height: win.height - 2 * win.cornerSize
    }

    ResizeHandle {
        edges: Qt.RightEdge
        x: win.width - win.edgeSize; y: win.cornerSize
        width: win.edgeSize; height: win.height - 2 * win.cornerSize
    }

    ResizeHandle {
        edges: Qt.TopEdge
        x: win.cornerSize; y: 0
        width: win.width - 2 * win.cornerSize; height: win.edgeSize
    }

    ResizeHandle {
        edges: Qt.BottomEdge
        x: win.cornerSize; y: win.height - win.edgeSize
        width: win.width - 2 * win.cornerSize; height: win.edgeSize
    }

    ResizeHandle {
        edges: Qt.LeftEdge | Qt.TopEdge
        x: 0; y: 0
        width: win.cornerSize; height: win.cornerSize
    }

    ResizeHandle {
        edges: Qt.RightEdge | Qt.TopEdge
        x: win.width - win.cornerSize; y: 0
        width: win.cornerSize; height: win.cornerSize
    }

    ResizeHandle {
        edges: Qt.LeftEdge | Qt.BottomEdge
        x: 0; y: win.height - win.cornerSize
        width: win.cornerSize; height: win.cornerSize
    }

    ResizeHandle {
        edges: Qt.RightEdge | Qt.BottomEdge
        x: win.width - win.cornerSize; y: win.height - win.cornerSize
        width: win.cornerSize; height: win.cornerSize
    }
}
