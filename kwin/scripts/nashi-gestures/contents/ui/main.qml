// Gestes du pavé tactile propres à Nashi. KWin garde les siens
// (4 doigts vers le haut : vue d'ensemble ; 4 doigts vers la gauche ou la
// droite : bureau voisin) ; Nashi prend les places libres.
// L'action de chaque geste se règle dans Réglages › Clavier et souris
// (kwinrc, groupe [Script-nashi-gestures]) ; elle est relue à chaque geste.
import QtQuick
import org.kde.kwin

Item {
    id: root

    // Valeurs par défaut, identiques à apps/settings/input/gesturesettings.cpp
    readonly property var defaults: ({
        swipeUp: "launcher",
        swipeDown: "desktop",
        pinchIn: "windows",
        pinchOut: "none"
    })

    function shortcut(component, name) {
        invoke.path = "/component/" + component
        invoke.arguments = [name]
        invoke.call()
    }

    function run(gesture) {
        const action = KWin.readConfig(gesture, defaults[gesture])
        switch (action) {
        case "launcher":
            shortcut("nashi_desktop", "toggle-launcher")
            break
        case "overview":
            shortcut("kwin", "Overview")
            break
        case "grid":
            shortcut("kwin", "Grid View")
            break
        case "windows":
            shortcut("kwin", "Expose")
            break
        case "desktop":
            Workspace.slotToggleShowDesktop()
            break
        case "minimize":
            Workspace.slotWindowMinimize()
            break
        case "maximize":
            Workspace.slotWindowMaximize()
            break
        case "close":
            Workspace.slotWindowClose()
            break
        }
    }

    DBusCall {
        id: invoke
        service: "org.kde.kglobalaccel"
        dbusInterface: "org.kde.kglobalaccel.Component"
        method: "invokeShortcut"
    }

    SwipeGestureHandler {
        direction: SwipeGestureHandler.Direction.Up
        fingerCount: 3
        deviceType: SwipeGestureHandler.Device.Touchpad
        onActivated: root.run("swipeUp")
    }

    SwipeGestureHandler {
        direction: SwipeGestureHandler.Direction.Down
        fingerCount: 3
        deviceType: SwipeGestureHandler.Device.Touchpad
        onActivated: root.run("swipeDown")
    }

    PinchGestureHandler {
        direction: PinchGestureHandler.Direction.Contracting
        fingerCount: 4
        onActivated: root.run("pinchIn")
    }

    PinchGestureHandler {
        direction: PinchGestureHandler.Direction.Expanding
        fingerCount: 4
        onActivated: root.run("pinchOut")
    }
}
