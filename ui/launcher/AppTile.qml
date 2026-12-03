import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Tuile d'une application du lanceur (maquette : .tile) : icône et
// nom, étoile si l'application est épinglée au dock. Clic : lancer ;
// clic droit : épingler / désépingler.
//
// Délégué de AppFilterModel : les rôles du modèle arrivent par les
// propriétés `required`.
Item {
    id: tile

    required property string desktopId
    required property string appName
    required property string appIcon
    required property string appCategory

    // L'application a été lancée (le lanceur se referme)
    signal launched()

    function launch() {
        AppLauncher.launch(tile.desktopId)
        tile.launched()
    }

    property bool favorite: FavoritesManager.isFavorite(tile.desktopId)

    Connections {
        target: FavoritesManager

        function onFavoritesChanged() {
            tile.favorite = FavoritesManager.isFavorite(tile.desktopId)
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.rightMargin: 10
        anchors.bottomMargin: 10

        radius: Theme.radiusMedium

        // Tuile de la maquette (.tile) : surface unie, liseré
        // d'accent au survol.
        color: Theme.surfaceColor

        border.width: 1
        border.color: mouse.containsMouse
            ? Theme.accentColor
            : "transparent"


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
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48
                radius: 17
                color: Qt.tint(Theme.panelColor, Theme.withAlpha(Theme.accentColor, 0.13))

                // Icône : nom de thème ou chemin absolu
                Button {
                    anchors.centerIn: parent

                    width: 44
                    height: 44

                    icon.name: tile.appIcon.startsWith("/") ? "" : tile.appIcon
                    icon.source: tile.appIcon.startsWith("/") ? "file://" + tile.appIcon : ""

                    icon.width: 34
                    icon.height: 34
                    icon.color: "transparent"

                    background: null
                    enabled: false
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

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true

        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor

        onClicked: function(event) {
            if (event.button === Qt.RightButton) {
                FavoritesManager.toggleFavorite(tile.desktopId)
                return
            }

            tile.launch()
        }
    }
}
