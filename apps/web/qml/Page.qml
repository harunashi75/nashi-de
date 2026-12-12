import QtQuick
import QtQuick.Window
import QtQuick.Effects
import QtWebEngine
import NashiKit

// Une page Web : une fenêtre sans barre de titre, sans onglets ni adresse. Les
// commandes (précédent, suivant, actualiser, fermer) n'apparaissent que sous le
// pointeur, en haut de la page. Le reste passe par la barre « Demande ».
NWindow {
    id: page

    property string pageId: ""
    // PageManager, qui ouvre les fenêtres que la page demande
    property QtObject manager
    // Le profil partagé de Nashi Web (main.cpp), gardé sur disque
    property WebEngineProfile profile
    property url startUrl

    readonly property url url: view.url
    readonly property bool loading: view.loading
    readonly property alias webView: view

    function goBack() { view.goBack() }
    function goForward() { view.goForward() }
    function reloadPage() { view.reload() }

    chrome: false
    width: 1100
    height: 720
    title: view.title !== "" ? view.title : view.url.toString()

    WebEngineView {
        id: view

        anchors.fill: parent
        // Avant l'adresse : la page doit se charger dans ce profil
        profile: page.profile
        settings.fullScreenSupportEnabled: true
        settings.javascriptCanOpenWindows: false

        // Les coins de la page suivent ceux de la fenêtre (arrondis sauf en
        // plein écran ou maximisée)
        layer.enabled: page.cornerRadius > 0 && GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: cornerMask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        onFullScreenRequested: request => {
            request.accept()
            page.visibility = request.toggleOn ? Window.FullScreen : Window.Windowed
        }
        // Rien n'est accordé sans demander : micro, caméra, position,
        // notifications restent refusés tant qu'aucune interface ne les propose
        onFeaturePermissionRequested: (securityOrigin, feature) =>
            grantFeaturePermission(securityOrigin, feature, false)
        // Un lien ou une connexion qui veut sa fenêtre : une nouvelle page, que
        // la demande remplit elle-même pour garder le lien avec celle-ci
        // (window.opener, indispensable aux connexions « avec Google »)
        onNewWindowRequested: request => {
            const popup = page.manager
                ? page.manager.openPopup(request.requestedGeometry,
                                         request.destination === WebEngineNewWindowRequest.InNewBackgroundTab)
                : null
            if (popup)
                request.openIn(popup.webView)
            else
                view.url = request.requestedUrl
        }
        // window.close() d'une fenêtre de connexion, une fois terminée
        onWindowCloseRequested: page.close()

        // Une page ouverte par une autre ne charge rien d'elle-même : la
        // demande la remplit (onNewWindowRequested)
        Component.onCompleted: {
            if (page.startUrl.toString() !== "")
                url = page.startUrl
        }
    }

    Rectangle {
        id: cornerMask

        anchors.fill: parent
        radius: page.cornerRadius
        layer.enabled: true
        visible: false
    }

    // Avancement du chargement
    Rectangle {
        anchors { left: parent.left; top: parent.top }
        width: parent.width * view.loadProgress / 100
        height: 2
        color: Theme.accentColor
        visible: view.loading
    }

    // Commandes contextuelles, sous le pointeur seulement
    HoverHandler {
        id: hover

        parent: page.contentItem
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    }

    Rectangle {
        id: controls

        readonly property bool shown: hover.hovered && hover.point.position.y < 64

        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 12 }
        width: row.width + 24
        height: 40
        radius: 20
        color: Theme.basePanelColor
        border.color: Theme.borderColor
        opacity: shown ? 1 : 0
        visible: opacity > 0

        Behavior on opacity {
            enabled: !Theme.reduceMotion
            NumberAnimation { duration: Theme.motionNormal }
        }

        Row {
            id: row

            anchors.centerIn: parent
            spacing: 4

            Repeater {
                model: [
                    { glyph: "‹", enabled: view.canGoBack, run: () => view.goBack(), label: qsTr("Précédent") },
                    { glyph: "›", enabled: view.canGoForward, run: () => view.goForward(), label: qsTr("Suivant") },
                    { glyph: "↻", enabled: true, run: () => view.reload(), label: qsTr("Actualiser") },
                    { glyph: "✕", enabled: true, run: () => page.close(), label: qsTr("Fermer") }
                ]

                delegate: Rectangle {
                    id: button

                    required property var modelData

                    width: 32
                    height: 32
                    radius: 16
                    color: area.containsMouse && modelData.enabled ? Theme.surfaceHoverColor : "transparent"
                    opacity: modelData.enabled ? 1 : 0.35

                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.label

                    Text {
                        anchors.centerIn: parent
                        text: button.modelData.glyph
                        color: Theme.textColor
                        font.pixelSize: 18
                    }

                    MouseArea {
                        id: area

                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: button.modelData.enabled
                        onClicked: button.modelData.run()
                    }
                }
            }
        }
    }
}
