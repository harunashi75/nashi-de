import QtQuick
import QtQuick.Controls
import QtQuick.Window

// Fenêtre d'app Nashi (maquette Nashi DE 1.1 : .window + .bar).
//
// Sans décoration KWin : NWindow dessine sa propre barre de titre
// (icône et titre à gauche, boutons ronds − □ × à droite), ses coins
// arrondis (26 px) et un liseré discret. Glisser la barre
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
    property url iconSource: ""
    // Pictogramme au trait (SVG blanc), teinté à l'accent comme
    // dans la maquette 1.3 ; prioritaire sur iconName / iconSource
    property url glyphSource: ""

    // Contenu : sous la barre de titre
    default property alias content: body.data

    // Le ciel étoilé derrière toute la fenêtre, barre de titre comprise
    property bool sky: true

    // Éléments en plus dans la barre, avant les boutons
    property alias headerItems: extraRow.data

    readonly property bool maximized:
        visibility === Window.Maximized
        || visibility === Window.FullScreen

    readonly property int cornerRadius: maximized ? 0 : Theme.radiusLarge
    readonly property int headerHeight: WindowMetrics.HeaderHeight
    readonly property bool compactWindow: width <= WindowMetrics.CompactWidth
    readonly property int contentMargin: compactWindow ? WindowMetrics.CompactContentMargin : WindowMetrics.ContentMargin

    // Faux : pas de barre de titre (lecteur vidéo en plein écran)
    property bool chrome: true

    function toggleMaximized() {
        if (maximized)
            showNormal()
        else
            showMaximized()
    }

    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // Rien n'a le clavier : le cadre le prend, pour entendre la frappe
    onActiveChanged: {
        if (active && (!activeFocusItem || activeFocusItem === contentItem))
            frame.forceActiveFocus()
    }

    minimumWidth: 480
    minimumHeight: 320

    // Infobulle partagée par tous les « ToolTip.text » de la fenêtre
    Item {
        id: toolTipStyle

        Component.onCompleted: {
            const tip = toolTipStyle.ToolTip.toolTip
            tip.padding = 8
            tip.leftPadding = 12
            tip.rightPadding = 12
            // Qt ne place dans la bulle qu'un élément sans parent visuel ;
            // sinon le texte reste caché sous la fenêtre. toolTipStyle en
            // reste propriétaire.
            const label = toolTipText.createObject(toolTipStyle, { tip: tip })
            label.parent = null
            tip.contentItem = label
            tip.background = toolTipBackground.createObject(toolTipStyle)
        }

        Component {
            id: toolTipText
            Text {
                property var tip
                textFormat: Text.PlainText
                text: tip.text
                color: Theme.textColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
        }

        Component {
            id: toolTipBackground
            Rectangle {
                radius: Theme.radiusMenuItem
                color: Theme.surfaceHoverColor
                border.color: Theme.borderColor
            }
        }
    }

    Rectangle {
        id: frame

        anchors.fill: parent

        radius: win.cornerRadius
        color: Theme.windowColor

        // Tout caractère que personne n'a pris va à la barre « Demande »
        Keys.onPressed: event => {
            const shortcut = event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)
            if (shortcut || event.text <= " " || event.text === "\u007f"
                    || win.visibility === Window.FullScreen)
                return
            ShellAsk.ask(event.text)
            event.accepted = true
        }

        Loader {
            anchors.fill: parent
            active: win.sky && win.chrome
            sourceComponent: NSky { radius: win.cornerRadius }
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
            height: win.chrome ? win.headerHeight : 0
            visible: win.chrome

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
                anchors.leftMargin: WindowMetrics.TitleLeftMargin
                anchors.verticalCenter: parent.verticalCenter

                spacing: WindowMetrics.TitleIconSpacing

                NIcon {
                    readonly property bool glyph: win.glyphSource.toString() !== ""

                    anchors.verticalCenter: parent.verticalCenter

                    visible: glyph || win.iconName !== "" || win.iconSource.toString() !== ""
                    name: glyph ? "" : win.iconName
                    source: glyph ? win.glyphSource : win.iconSource
                    tint: glyph || win.iconSource.toString() === "" ? Theme.accentTextColor : "transparent"
                    size: glyph || win.iconSource.toString() !== "" ? WindowMetrics.TitleIconSize : 17
                    horizontalPadding: 0
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter

                    text: win.title
                    color: Theme.textColor
                    font.pixelSize: 14
                    font.weight: Font.Bold
                }
            }

            Row {
                anchors.right: parent.right
                anchors.rightMargin: WindowMetrics.TitleRightMargin
                anchors.verticalCenter: parent.verticalCenter

                spacing: WindowMetrics.TitleButtonSpacing

                Row {
                    id: extraRow

                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6
                }

                NWindowButton {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !ThemeManager.managedWindows
                    iconSource: "qrc:/qt/qml/NashiKit/icons/window-minimize.svg"
                    Accessible.name: qsTr("Réduire")
                    onClicked: win.showMinimized()
                }

                NWindowButton {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !ThemeManager.managedWindows
                    iconSource: win.maximized ? "qrc:/qt/qml/NashiKit/icons/window-restore.svg"
                        : "qrc:/qt/qml/NashiKit/icons/window-maximize.svg"
                    Accessible.name: win.maximized ? qsTr("Restaurer") : qsTr("Agrandir")
                    onClicked: win.toggleMaximized()
                }

                NWindowButton {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !ThemeManager.managedWindows
                    iconSource: "qrc:/qt/qml/NashiKit/icons/window-close.svg"
                    Accessible.name: qsTr("Fermer")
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

        // Liseré (maquette : border 1px #ffffff15), un peu plus marqué
        // quand la fenêtre est active. Par-dessus le contenu.
        Rectangle {
            anchors.fill: parent

            radius: parent.radius
            color: "transparent"

            border.width: win.maximized ? 0 : 1
            border.color: win.active
                ? Theme.withAlpha(Theme.accentColor, 0.35)
                : Theme.borderColor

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
