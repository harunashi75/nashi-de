#pragma once

#include <QList>
#include <QString>

namespace Core {

// Les pages de Nashi Réglages (apps/settings/home/Main.qml), pour la ligne et
// pour « ouvre les réglages … ». Les mots qui les trouvent sont dans les
// lexiques d'Airi (« words », clé « settings:<id> »)
struct SettingsPage {
    const char *id;
    const char *icon;
    // En français : à traduire (contexte « SystemCapabilities »)
    const char *title;
};

const QList<SettingsPage> &settingsPages();

}
