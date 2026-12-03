import QtQuick
import QtWebEngine
import NashiUI
import NashiKit

// Nashi Flow : fond animé en HTML (nashi-flow.html, repris de la
// maquette design/). Chargé par DesktopBackground via un Loader : sans
// QtWebEngine, le fond fixe NWallpaper reste affiché.
WebEngineView {
    id: view

    // Bureau caché par une fenêtre : l'animation s'arrête
    property bool covered: false

    readonly property bool animate:
        !covered && !Theme.reduceMotion && !Theme.calmInterface
    readonly property string flowTheme: Theme.flowLight ? "light" : "dark"
    property bool ready: false

    function sync() {
        if (!ready)
            return

        runJavaScript("NashiWallpaper.setTheme('" + flowTheme + "');"
            + "NashiWallpaper.setFPS(30);"
            + "NashiWallpaper." + (animate ? "resume" : "pause") + "();")
    }

    onAnimateChanged: sync()
    onFlowThemeChanged: sync()

    url: Qt.resolvedUrl("nashi-flow.html")
    backgroundColor: Theme.flowLight ? "#dedbea" : "#21183d"

    // Un fond d'écran : ni clavier, ni souris, ni menu
    enabled: false

    onLoadingChanged: info => {
        if (info.status === WebEngineView.LoadSucceededStatus) {
            ready = true
            sync()
        }
    }

    // Moteur de rendu mort (pilote, mémoire) : on le relance
    onRenderProcessTerminated: {
        ready = false
        restart.start()
    }

    Timer {
        id: restart

        interval: 2000
        onTriggered: view.reload()
    }
}
