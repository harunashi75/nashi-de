import QtQuick
import QtQuick.Controls
import QtQuick.Window

// Fenêtre d'app Nashi, en Calme (design/calme/apps.html) : du papier.
//
// Sans décoration KWin : en haut, le titre seul, centré et discret ;
// « réduire · agrandir · fermer » n'apparaissent qu'au survol. Coins
// à peine adoucis, un trait fin. Glisser la barre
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

    // Le ciel étoilé d'Orbite : abandonné par Calme, gardé pour ne rien casser
    property bool sky: false

    // Éléments en plus dans la barre, au bord droit
    property alias headerItems: extraRow.data

    // À la place du titre centré, si l'app en veut un à elle (l'adresse du
    // Web, le fichier de l'Éditeur). Il reçoit la largeur libre au centre.
    property Component titleComponent: null
    // Faux quand la page s'annonce déjà en grand : l'en-tête ne le répète pas.
    // « title » reste le nom de la fenêtre pour le bureau
    property bool headerTitle: true
    readonly property real titleRoom: width - 2 * (windowWords.width + extraRow.width + 40)

    readonly property bool maximized:
        visibility === Window.Maximized
        || visibility === Window.FullScreen

    readonly property int cornerRadius: maximized ? 0 : Theme.radiusLarge
    readonly property int headerHeight: WindowMetrics.HeaderHeight
    readonly property bool compactWindow: width <= WindowMetrics.CompactWidth
    readonly property int contentMargin: compactWindow ? WindowMetrics.CompactContentMargin : WindowMetrics.ContentMargin

    // La colonne d'une page : au milieu quand la fenêtre est large, d'un bord
    // à l'autre (moins la marge) quand elle partage l'écran
    readonly property int pageMargin: width < 700 ? 28 : 56
    readonly property real pageWidth: Math.min(840, width - 2 * pageMargin)
    // De part et d'autre de la colonne, assez de place pour y écrire un mot
    readonly property bool wideMargins: (width - pageWidth) / 2 >= Theme.scaled(150)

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

    // Tab mène à un élément coupé ou hors de la vue : la page défile jusqu'à
    // lui. Un clic ne vise que du visible, et ne doit rien faire bouger
    onActiveFocusItemChanged: {
        const item = activeFocusItem
        if (item && item.focusReason === Qt.MouseFocusReason)
            return
        for (let view = item ? item.parent : null; view; view = view.parent) {
            if (!(view instanceof Flickable))
                continue
            const top = item.mapToItem(view, 0, 0).y
            if (item.height > view.height || (top >= 0 && top + item.height <= view.height))
                return
            const wanted = view.contentY + (top < 0 ? top - 24 : top + item.height - view.height + 24)
            view.contentY = Math.max(view.originY,
                Math.min(view.originY + view.contentHeight - view.height, wanted))
            return
        }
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

            HoverHandler { id: headerHover }

            // Calme : le titre, centré et discret ; ni icône ni boutons ronds
            Loader {
                anchors.centerIn: parent
                width: Math.max(0, win.titleRoom)
                height: parent.height
                active: win.titleComponent !== null
                sourceComponent: win.titleComponent
            }

            Text {
                anchors.centerIn: parent
                visible: win.titleComponent === null && win.headerTitle
                width: Math.min(implicitWidth, win.titleRoom)

                text: win.title
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                color: win.active ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: Theme.scaled(13)

                Behavior on color { ColorAnimation { duration: Theme.motionNormal } }
            }

            Row {
                id: extraRow

                anchors.right: parent.right
                anchors.rightMargin: WindowMetrics.TitleRightMargin + 4
                anchors.verticalCenter: parent.verticalCenter
                spacing: 18
            }

            // Réduire, agrandir, fermer : des mots, seulement quand on survole le
            // haut. À gauche des éléments de l'app, qui restent au bord : cachés,
            // ils ne laissent pas un trou, et rien ne bouge quand ils paraissent
            Row {
                id: windowWords

                anchors.right: extraRow.left
                anchors.rightMargin: extraRow.width > 0 ? 22 : 0
                anchors.verticalCenter: parent.verticalCenter
                spacing: 18
                visible: !ThemeManager.managedWindows
                opacity: headerHover.hovered || activeFocusItemInside ? 1 : 0

                readonly property bool activeFocusItemInside: minimizeWord.activeFocus || maximizeWord.activeFocus || closeWord.activeFocus

                Behavior on opacity { NumberAnimation { duration: Theme.motionNormal } }

                NWindowButton {
                    id: minimizeWord
                    text: qsTr("réduire")
                    Accessible.name: qsTr("Réduire")
                    onClicked: win.showMinimized()
                }

                NWindowButton {
                    id: maximizeWord
                    text: win.maximized ? qsTr("restaurer") : qsTr("agrandir")
                    Accessible.name: win.maximized ? qsTr("Restaurer") : qsTr("Agrandir")
                    onClicked: win.toggleMaximized()
                }

                NWindowButton {
                    id: closeWord
                    text: qsTr("fermer")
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
            border.color: Theme.lineColor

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
