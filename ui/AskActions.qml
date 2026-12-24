import QtQuick
import NashiUI
import NashiKit

// Actions système et pages des Réglages, trouvées par leur titre ou par les
// mots des lexiques d'Airi (« words », apps/airi/intents/lexicon).
// « kind » : la demande faite à Nashi Core, qui la note au journal
QtObject {
    // Les mots sont lus à chaque recherche : le lexique d'une nouvelle langue
    // arrive après que les titres se sont retraduits
    function find(query) {
        return LineWords.matchActions(query, list.map(action =>
            Object.assign({ keywords: IntentEngine.words(action.id) }, action)))
    }

    readonly property var list: [
        { id: "lock", kind: "session.lock", title: qsTr("Verrouiller l’écran"), subtitle: qsTr("Session"), glyph: "action-lock", available: PowerControl.canLock },
        { id: "sleep", kind: "session.suspend", title: qsTr("Mettre en veille"), subtitle: qsTr("Session"), glyph: "action-suspend", available: PowerControl.canSuspend },
        { id: "hibernate", kind: "session.hibernate", title: qsTr("Hiberner"), subtitle: qsTr("Session"), glyph: "action-suspend", available: PowerControl.canHibernate },
        { id: "logout", kind: "session.logout", title: qsTr("Se déconnecter"), subtitle: qsTr("Session"), glyph: "action-logout", available: true, confirm: true },
        { id: "reboot", kind: "session.reboot", title: qsTr("Redémarrer"), subtitle: qsTr("Session"), glyph: "action-restart", available: PowerControl.canReboot, confirm: true },
        { id: "off", kind: "session.poweroff", title: qsTr("Éteindre"), subtitle: qsTr("Session"), glyph: "shell-power", available: PowerControl.canPowerOff, confirm: true },
        { id: "theme", kind: Theme.darkMode ? "theme.light" : "theme.dark", title: Theme.darkMode ? qsTr("Passer en mode clair") : qsTr("Passer en mode sombre"), subtitle: qsTr("Apparence"), glyph: Theme.darkMode ? "shell-sun" : "shell-moon", available: true },
        { id: "dnd", kind: ThemeManager.doNotDisturb ? "dnd.off" : "dnd.on", title: ThemeManager.doNotDisturb ? qsTr("Désactiver le mode calme") : qsTr("Activer le mode calme"), subtitle: qsTr("Notifications"), glyph: "shell-bell-off", available: true },
        { id: "bluetooth", kind: BluetoothControl.bluetoothEnabled ? "bluetooth.off" : "bluetooth.on", title: BluetoothControl.bluetoothEnabled ? qsTr("Désactiver le Bluetooth") : qsTr("Activer le Bluetooth"), subtitle: qsTr("Réglages rapides"), glyph: BluetoothControl.bluetoothEnabled ? "shell-bluetooth" : "shell-bluetooth-off", available: BluetoothControl.bluetoothAvailable },
        { id: "desktop", title: qsTr("Revenir au repos"), subtitle: qsTr("Fenêtres"), glyph: "settings-desktop", available: true },
        { id: "nightlight", kind: NightLightSettings.active ? "nightlight.off" : "nightlight.on", title: qsTr("Lumière nuit"), subtitle: qsTr("Affichage"), glyph: "shell-moon", available: NightLightSettings.available },
        { id: "tray", title: qsTr("En arrière-plan"), subtitle: qsTr("Applications"), glyph: "shell-settings", available: true },
        { id: "clipboard", title: qsTr("Presse-papiers"), subtitle: qsTr("Ce qui a été copié"), glyph: "action-run", available: true },
        { id: "settings:appearance", title: qsTr("Apparence"), subtitle: qsTr("Réglages"), glyph: "settings-appearance", available: true },
        { id: "settings:windows", title: qsTr("Fenêtres"), subtitle: qsTr("Réglages"), glyph: "settings-windows", available: true },
        { id: "settings:network", title: qsTr("Réseau"), subtitle: qsTr("Réglages"), glyph: "settings-network", available: true },
        { id: "settings:bluetooth", title: qsTr("Bluetooth"), subtitle: qsTr("Réglages"), glyph: "settings-bluetooth", available: true },
        { id: "settings:display", title: qsTr("Affichage"), subtitle: qsTr("Réglages"), glyph: "settings-display", available: true },
        { id: "settings:sound", title: qsTr("Son"), subtitle: qsTr("Réglages"), glyph: "settings-sound", available: true },
        { id: "settings:printers", title: qsTr("Imprimantes"), subtitle: qsTr("Réglages"), glyph: "settings-printers", available: true },
        { id: "settings:region", title: qsTr("Langue, région et heure"), subtitle: qsTr("Réglages"), glyph: "settings-region", available: true },
        { id: "settings:notifications", title: qsTr("Notifications"), subtitle: qsTr("Réglages"), glyph: "settings-notifications", available: true },
        { id: "settings:power", title: qsTr("Énergie"), subtitle: qsTr("Réglages"), glyph: "settings-power", available: true },
        { id: "settings:keyboard", title: qsTr("Clavier et souris"), subtitle: qsTr("Réglages"), glyph: "settings-keyboard", available: true },
        { id: "settings:shortcuts", title: qsTr("Raccourcis"), subtitle: qsTr("Réglages"), glyph: "settings-keyboard", available: true },
        { id: "settings:account", title: qsTr("Compte"), subtitle: qsTr("Réglages"), glyph: "settings-account", available: true },
        { id: "settings:accessibility", title: qsTr("Accessibilité"), subtitle: qsTr("Réglages"), glyph: "settings-accessibility", available: true },
        { id: "settings:default-apps", title: qsTr("Applications par défaut"), subtitle: qsTr("Réglages"), glyph: "settings-default-apps", available: true },
        { id: "settings:updates", title: qsTr("Mises à jour"), subtitle: qsTr("Réglages"), glyph: "settings-updates", available: true },
        { id: "settings:about", title: qsTr("À propos"), subtitle: qsTr("Réglages"), glyph: "settings-about", available: true }
    ]
}
