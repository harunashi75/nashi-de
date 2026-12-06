#pragma once

#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

// Dispositions de clavier connues de XKB (rules/evdev.xml), pour Réglages
// et nashi-install. Chaque choix est { id, label } ; les libellés sont
// ceux du registre, en anglais.
namespace Nashi::Xkb {

struct Registry {
    QVariantList layouts;                     // triées par libellé
    QHash<QString, QVariantList> variants;    // par disposition
};

// Lit $XKB_CONFIG_ROOT (par défaut /usr/share/X11/xkb) ; vide si absent
Registry load();

QVariantMap choice(const QString &id, const QString &label);
void sortChoices(QVariantList &choices);

}
