import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Tuile d'une application dans la Library : icône, nom, catégorie,
// étoile si l'application est épinglée au dock. Clic : lancer ;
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

    // L'application a été lancée (la Library se referme)
    signal launched()

    property bool favorite: FavoritesManager.isFavorite(tile.desktopId)

    Connections {
        target: FavoritesManager

        function onFavoritesChanged() {
            tile.favorite = FavoritesManager.isFavorite(tile.desktopId)
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 8

        radius: 24

        // Carte légèrement teintée d'accent (maquette :
        // gradient(accent-softer, card-bg)), plus claire
        // et soulevée au survol.
        color: Theme.darkMode
            ? Qt.rgba(1, 1, 1, mouse.containsMouse ? 0.13 : 0.06)
            : Qt.rgba(1, 1, 1, mouse.containsMouse ? 0.98 : 0.62)

        border.width: 1
        border.color: mouse.containsMouse
            ? Qt.rgba(Theme.accentColor.r, Theme.accentColor.g, Theme.accentColor.b, 0.35)
            : Theme.hairlineColor

        transform: Translate {
            y: mouse.containsMouse ? -5 : 0

            Behavior on y {
                NumberAnimation {
                    duration: 180 * Theme.motionScale
                    easing.type: Easing.OutCubic
                }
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

            spacing: 4

            Item {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 56
                Layout.preferredHeight: 56

                // Icône : nom de thème ou chemin absolu
                Button {
                    anchors.centerIn: parent

                    width: 52
                    height: 52

                    icon.name: tile.appIcon.startsWith("/") ? "" : tile.appIcon
                    icon.source: tile.appIcon.startsWith("/") ? "file://" + tile.appIcon : ""

                    icon.width: 46
                    icon.height: 46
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
                        color: "white"
                        font.pixelSize: 10
                    }
                }
            }

            Text {
                Layout.fillWidth: true

                text: tile.appName

                color: Theme.textColor
                font.pixelSize: 12
                font.weight: Font.DemiBold

                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                Layout.fillWidth: true

                text: tile.appCategory

                color: Theme.mutedTextColor
                font.pixelSize: 10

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

            AppLauncher.launch(tile.desktopId)
            tile.launched()
        }
    }
}
