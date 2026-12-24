#include "settingspages.h"

#include <QCoreApplication>

namespace Core {

const QList<SettingsPage> &settingsPages()
{
    static const QList<SettingsPage> pages {
        { "appearance", "settings-appearance", QT_TRANSLATE_NOOP("SystemCapabilities", "Apparence") },
        { "desktop", "settings-desktop", QT_TRANSLATE_NOOP("SystemCapabilities", "Bureau") },
        { "windows", "settings-windows", QT_TRANSLATE_NOOP("SystemCapabilities", "Fenêtres") },
        { "network", "settings-network", QT_TRANSLATE_NOOP("SystemCapabilities", "Réseau") },
        { "bluetooth", "settings-bluetooth", QT_TRANSLATE_NOOP("SystemCapabilities", "Bluetooth") },
        { "web", "settings-web", QT_TRANSLATE_NOOP("SystemCapabilities", "Web") },
        { "display", "settings-display", QT_TRANSLATE_NOOP("SystemCapabilities", "Affichage") },
        { "sound", "settings-sound", QT_TRANSLATE_NOOP("SystemCapabilities", "Son") },
        { "printers", "settings-printers", QT_TRANSLATE_NOOP("SystemCapabilities", "Imprimantes") },
        { "region", "settings-region", QT_TRANSLATE_NOOP("SystemCapabilities", "Langue, région et heure") },
        { "airi", "settings-airi", QT_TRANSLATE_NOOP("SystemCapabilities", "Airi") },
        { "notifications", "settings-notifications", QT_TRANSLATE_NOOP("SystemCapabilities", "Notifications") },
        { "power", "settings-power", QT_TRANSLATE_NOOP("SystemCapabilities", "Énergie") },
        { "keyboard", "settings-keyboard", QT_TRANSLATE_NOOP("SystemCapabilities", "Clavier et souris") },
        { "shortcuts", "settings-keyboard", QT_TRANSLATE_NOOP("SystemCapabilities", "Raccourcis") },
        { "account", "settings-account", QT_TRANSLATE_NOOP("SystemCapabilities", "Compte") },
        { "accessibility", "settings-accessibility", QT_TRANSLATE_NOOP("SystemCapabilities", "Accessibilité") },
        { "startup", "settings-power", QT_TRANSLATE_NOOP("SystemCapabilities", "Démarrage") },
        { "default-apps", "settings-default-apps", QT_TRANSLATE_NOOP("SystemCapabilities", "Applications par défaut") },
        { "memory", "settings-memory", QT_TRANSLATE_NOOP("SystemCapabilities", "Mémoire") },
        { "permissions", "settings-permissions", QT_TRANSLATE_NOOP("SystemCapabilities", "Permissions") },
        { "updates", "settings-updates", QT_TRANSLATE_NOOP("SystemCapabilities", "Mises à jour") },
        { "about", "settings-about", QT_TRANSLATE_NOOP("SystemCapabilities", "À propos") },
    };
    return pages;
}

}
