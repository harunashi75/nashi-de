import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Tuile d'une application du lanceur (maquette : .tile) : icône et
// nom, étoile si l'application est épinglée au dock. Clic : lancer ;
// clic droit : menu.
Item {
    id: tile

    required property string desktopId
    required property string appName
    required property string appIcon

    // L'application a été lancée (le lanceur se referme)
    signal launched()

    // Clic droit, en coordonnées de la tuile
    signal menuRequested(real x, real y)

    function launch() {
        AppLauncher.launch(tile.desktopId)
        tile.launched()
    }

    property bool favorite: FavoritesManager.isFavorite(tile.desktopId)

    // Clavier et lecteur d'écran : Tab pour y arriver, Entrée ou Espace
    // pour lancer, touche Menu ou Maj+F10 pour le menu
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: tile.appName
    Accessible.description: tile.favorite
        ? qsTr("Épinglée au dock") : ""
    Accessible.onPressAction: tile.launch()

    Keys.onReturnPressed: tile.launch()
    Keys.onEnterPressed: tile.launch()
    Keys.onSpacePressed: tile.launch()
    Keys.onMenuPressed: tile.menuRequested(card.width / 2, card.height / 2)
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier)) {
            tile.menuRequested(card.width / 2, card.height / 2)
            event.accepted = true
        }
    }

    // Garde la tuile focalisée visible dans la liste qui défile
    onActiveFocusChanged: {
        if (!activeFocus)
            return

        let flick = tile.parent
        while (flick && flick.contentY === undefined)
            flick = flick.parent

        if (!flick)
            return

        const top = tile.mapToItem(flick.contentItem, 0, 0).y
        if (top < flick.contentY)
            flick.contentY = top
        else if (top + tile.height > flick.contentY + flick.height)
            flick.contentY = top + tile.height - flick.height
    }

    Connections {
        target: FavoritesManager

        function onFavoritesChanged() {
            tile.favorite = FavoritesManager.isFavorite(tile.desktopId)
        }
    }

    Rectangle {
        id: card

        anchors.fill: parent
        anchors.rightMargin: 10
        anchors.bottomMargin: 10

        radius: Theme.radiusMedium

        // Tuile de la maquette (.tile) : surface unie, liseré
        // d'accent au survol.
        // Même teinte, seule l'opacité change : une transition depuis
        // « transparent » passerait par du gris
        color: Theme.withAlpha(Theme.surfaceColor, mouse.containsMouse || tile.activeFocus ? 1 : 0)

        border.width: tile.activeFocus ? 2 : 1
        border.color: tile.activeFocus
            ? Theme.accentColor
            : Theme.withAlpha(Theme.accentColor, mouse.containsMouse ? 0.55 : 0)

        Behavior on border.color {
            ColorAnimation {
                duration: 140 * Theme.motionScale
            }
        }


        Behavior on color {
            ColorAnimation {
                duration: 140 * Theme.motionScale
            }
        }

        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width - 12

            spacing: 8

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 54
                Layout.preferredHeight: 54
                radius: 19
                scale: mouse.containsMouse ? 1.08 : 1

                Behavior on scale {
                    NumberAnimation { duration: Theme.motionFast; easing.type: Easing.OutCubic }
                }

                // Pastille douce : l'accent, plus marqué en haut
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.26 : 0.48) }
                    GradientStop { position: 1; color: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.10 : 0.20) }
                }

                // Icône : nom de thème ou chemin absolu, en couleurs
                NIcon {
                    anchors.centerIn: parent

                    readonly property bool path: tile.appIcon.startsWith("/")

                    name: path ? "" : tile.appIcon
                    source: path ? "file://" + tile.appIcon : ""
                    size: glyph !== "" ? 28 : 36
                    horizontalPadding: 0
                    tint: glyph !== "" ? Theme.accentTextColor : "transparent"
                }

                // Favori
                Rectangle {
                    visible: tile.favorite

                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.topMargin: -2
                    anchors.rightMargin: -6

                    width: 18
                    height: 18
                    radius: 9

                    color: Theme.accentColor

                    border.width: 2
                    border.color: Theme.strongGlassColor

                    Text {
                        anchors.centerIn: parent

                        text: "★"
                        color: Theme.inkColor
                        font.pixelSize: 10
                    }
                }
            }

            Text {
                Layout.fillWidth: true

                text: tile.appName

                color: Theme.textColor
                font.pixelSize: 12

                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }

        }
    }

    // Zone de clic = la tuile visible, sans la marge entre tuiles
    MouseArea {
        id: mouse

        anchors.fill: card

        hoverEnabled: true

        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor

        onClicked: function(event) {
            if (event.button === Qt.RightButton) {
                tile.menuRequested(event.x, event.y)
                return
            }

            tile.launch()
        }
    }
}
