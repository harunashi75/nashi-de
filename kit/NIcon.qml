import QtQuick
import QtQuick.Controls

// Icône teintée aux couleurs Nashi. Les noms symboliques connus sont
// dessinés par les glyphes au trait de la maquette, pas par Breeze.
// Décorative : à placer sous une MouseArea si elle doit être cliquable.
Button {
    id: root

    property string name: ""
    property url source: ""
    property color tint: "#888888"
    property int size: 18

    // Nom de thème -> glyphe de kit/icons ; un nom absent vient du thème
    readonly property var glyphs: ({
        "org.nashi.Files": "app-files",
        "org.nashi.Terminal": "app-terminal",
        "org.nashi.Calculator": "app-calculator",
        "org.nashi.Calendar": "app-calendar",
        "org.nashi.Settings": "app-settings",
        "network-wireless-symbolic": "shell-wifi",
        "network-wireless-signal-excellent-symbolic": "shell-wifi",
        "network-wireless-signal-good-symbolic": "shell-wifi-good",
        "network-wireless-signal-ok-symbolic": "shell-wifi-ok",
        "network-wireless-signal-weak-symbolic": "shell-wifi-weak",
        "network-wired-symbolic": "shell-wired",
        "preferences-system-bluetooth-symbolic": "settings-bluetooth",
        "weather-clear-night-symbolic": "shell-moon",
        "notifications-disabled-symbolic": "shell-bell-off",
        "display-brightness-symbolic": "shell-sun",
        "audio-volume-muted-symbolic": "shell-mute",
        "audio-volume-low-symbolic": "shell-volume-low",
        "audio-volume-medium-symbolic": "shell-volume-medium",
        "audio-volume-high-symbolic": "shell-sound",
        "battery-symbolic": "shell-battery",
        "battery-full-charging-symbolic": "shell-battery-charging",
        "preferences-system-symbolic": "app-settings",
        "system-file-manager-symbolic": "app-files",
        "utilities-terminal-symbolic": "app-terminal",
        "view-refresh-symbolic": "action-refresh",
        "user-desktop-symbolic": "settings-desktop",
        "video-display-symbolic": "settings-display",
        "system-lock-screen-symbolic": "action-lock",
        "object-locked-symbolic": "action-lock",
        "system-suspend-symbolic": "action-suspend",
        "media-playback-pause-symbolic": "action-suspend",
        "system-log-out-symbolic": "action-logout",
        "system-reboot-symbolic": "action-restart",
        "system-shutdown-symbolic": "shell-power",
        "go-down-symbolic": "action-download",
        "application-x-executable-symbolic": "device-app",
        "user-identity-symbolic": "settings-account",
        "preferences-desktop-screensaver-symbolic": "device-screensaver",
        "input-keyboard-symbolic": "settings-keyboard",
        "preferences-desktop-keyboard-shortcut-symbolic": "settings-keyboard",
        "preferences-desktop-accessibility-symbolic": "settings-accessibility",
        "system-run-symbolic": "action-run",
        "preferences-system-login-symbolic": "action-login",
        "document-open-symbolic": "action-open",
        "messagebox_warning-symbolic": "action-warning",
        "audio-headphones-symbolic": "device-headphones",
        "input-mouse-symbolic": "device-mouse",
        "phone-symbolic": "device-phone"
    })
    readonly property string glyph: glyphs[name] || ""

    implicitWidth: size
    implicitHeight: size

    icon.name: root.glyph !== "" ? "" : root.name
    icon.source: root.glyph !== "" ? Qt.resolvedUrl("icons/" + root.glyph + ".svg") : root.source
    icon.width: root.size
    icon.height: root.size
    icon.color: root.tint

    display: AbstractButton.IconOnly
    flat: true
    padding: 0
    background: null
    focusPolicy: Qt.NoFocus
    hoverEnabled: false
    // Un Button actif avalerait les clics du bouton qui le porte
    enabled: false
}
