import QtQuick
import NashiUI
import NashiKit

// Actions système et pages des Réglages, trouvées par mots-clés.
// « kind » : la demande faite à Nashi Core, qui la note au journal
QtObject {
    readonly property var list: [
        { id: "lock", kind: "session.lock", title: qsTr("Verrouiller l’écran"), subtitle: qsTr("Session"), glyph: "action-lock", keywords: "verrouiller lock ecran", available: PowerControl.canLock },
        { id: "sleep", kind: "session.suspend", title: qsTr("Mettre en veille"), subtitle: qsTr("Session"), glyph: "action-suspend", keywords: "veille suspendre sleep suspend", available: PowerControl.canSuspend },
        { id: "hibernate", kind: "session.hibernate", title: qsTr("Hiberner"), subtitle: qsTr("Session"), glyph: "action-suspend", keywords: "hiberner hibernation hibernate", available: PowerControl.canHibernate },
        { id: "logout", kind: "session.logout", title: qsTr("Se déconnecter"), subtitle: qsTr("Session"), glyph: "action-logout", keywords: "deconnecter deconnexion quitter session logout", available: true, confirm: true },
        { id: "reboot", kind: "session.reboot", title: qsTr("Redémarrer"), subtitle: qsTr("Session"), glyph: "action-restart", keywords: "redemarrer reboot restart", available: PowerControl.canReboot, confirm: true },
        { id: "off", kind: "session.poweroff", title: qsTr("Éteindre"), subtitle: qsTr("Session"), glyph: "shell-power", keywords: "eteindre arreter shutdown poweroff", available: PowerControl.canPowerOff, confirm: true },
        { id: "theme", kind: Theme.darkMode ? "theme.light" : "theme.dark", title: Theme.darkMode ? qsTr("Passer en mode clair") : qsTr("Passer en mode sombre"), subtitle: qsTr("Apparence"), glyph: Theme.darkMode ? "shell-sun" : "shell-moon", keywords: "theme mode sombre clair dark light apparence", available: true },
        { id: "dnd", kind: ThemeManager.doNotDisturb ? "dnd.off" : "dnd.on", title: ThemeManager.doNotDisturb ? qsTr("Désactiver le mode calme") : qsTr("Activer le mode calme"), subtitle: qsTr("Notifications"), glyph: "shell-bell-off", keywords: "calme ne pas deranger notifications silence dnd calm", available: true },
        { id: "bluetooth", kind: BluetoothControl.bluetoothEnabled ? "bluetooth.off" : "bluetooth.on", title: BluetoothControl.bluetoothEnabled ? qsTr("Désactiver le Bluetooth") : qsTr("Activer le Bluetooth"), subtitle: qsTr("Réglages rapides"), glyph: BluetoothControl.bluetoothEnabled ? "shell-bluetooth" : "shell-bluetooth-off", keywords: "bluetooth casque appareils", available: BluetoothControl.bluetoothAvailable },
        { id: "desktop", title: qsTr("Revenir au repos"), subtitle: qsTr("Fenêtres"), glyph: "settings-desktop", keywords: "repos afficher bureau desktop masquer fenetres", available: true },
        { id: "nightlight", kind: NightLightSettings.active ? "nightlight.off" : "nightlight.on", title: qsTr("Lumière nuit"), subtitle: qsTr("Affichage"), glyph: "shell-moon", keywords: "lumiere nuit veilleuse night light", available: NightLightSettings.available },
        { id: "tray", title: qsTr("En arrière-plan"), subtitle: qsTr("Applications"), glyph: "shell-settings", keywords: "arriere plan background tray zone notification discord steam", available: true },
        { id: "clipboard", title: qsTr("Presse-papiers"), subtitle: qsTr("Ce qui a été copié"), glyph: "action-run", keywords: "presse papiers clipboard copie copier coller", available: true },
        { id: "settings:appearance", title: qsTr("Apparence"), subtitle: qsTr("Réglages"), glyph: "settings-appearance", keywords: "apparence theme couleurs accent", available: true },
        { id: "settings:windows", title: qsTr("Fenêtres"), subtitle: qsTr("Réglages"), glyph: "settings-windows", keywords: "fenetres alt tab mosaique effets coin actif", available: true },
        { id: "settings:network", title: qsTr("Réseau"), subtitle: qsTr("Réglages"), glyph: "settings-network", keywords: "reseau wifi internet vpn ethernet", available: true },
        { id: "settings:bluetooth", title: qsTr("Bluetooth"), subtitle: qsTr("Réglages"), glyph: "settings-bluetooth", keywords: "bluetooth appareils casque", available: true },
        { id: "settings:display", title: qsTr("Affichage"), subtitle: qsTr("Réglages"), glyph: "settings-display", keywords: "affichage ecran ecrans resolution echelle luminosite veilleuse", available: true },
        { id: "settings:sound", title: qsTr("Son"), subtitle: qsTr("Réglages"), glyph: "settings-sound", keywords: "son audio volume micro haut parleurs", available: true },
        { id: "settings:printers", title: qsTr("Imprimantes"), subtitle: qsTr("Réglages"), glyph: "settings-printers", keywords: "imprimantes impression printer", available: true },
        { id: "settings:region", title: qsTr("Langue, région et heure"), subtitle: qsTr("Réglages"), glyph: "settings-region", keywords: "langue region heure date fuseau formats", available: true },
        { id: "settings:notifications", title: qsTr("Notifications"), subtitle: qsTr("Réglages"), glyph: "settings-notifications", keywords: "notifications alertes", available: true },
        { id: "settings:power", title: qsTr("Énergie"), subtitle: qsTr("Réglages"), glyph: "settings-power", keywords: "energie batterie veille alimentation capot", available: true },
        { id: "settings:keyboard", title: qsTr("Clavier et souris"), subtitle: qsTr("Réglages"), glyph: "settings-keyboard", keywords: "clavier souris pave tactile touchpad disposition", available: true },
        { id: "settings:shortcuts", title: qsTr("Raccourcis"), subtitle: qsTr("Réglages"), glyph: "settings-keyboard", keywords: "raccourcis clavier shortcuts", available: true },
        { id: "settings:account", title: qsTr("Compte"), subtitle: qsTr("Réglages"), glyph: "settings-account", keywords: "compte utilisateur mot passe", available: true },
        { id: "settings:accessibility", title: qsTr("Accessibilité"), subtitle: qsTr("Réglages"), glyph: "settings-accessibility", keywords: "accessibilite animations transparence", available: true },
        { id: "settings:default-apps", title: qsTr("Applications par défaut"), subtitle: qsTr("Réglages"), glyph: "settings-default-apps", keywords: "applications defaut navigateur courrier", available: true },
        { id: "settings:updates", title: qsTr("Mises à jour"), subtitle: qsTr("Réglages"), glyph: "settings-updates", keywords: "mises jour updates paquets", available: true },
        { id: "settings:about", title: qsTr("À propos"), subtitle: qsTr("Réglages"), glyph: "settings-about", keywords: "propos version systeme", available: true }
    ]
}
