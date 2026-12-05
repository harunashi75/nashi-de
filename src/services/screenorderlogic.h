#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Choix des écrans du shell, sans dépendre de KScreen ni de Qt GUI
namespace ScreenOrderLogic
{

struct Output {
    QString name;
    bool enabled = true;
    // Priorité KScreen : 1 = écran principal, 0 = sans priorité
    unsigned priority = 0;
};

// Écran principal : la plus petite priorité non nulle parmi les écrans
// allumés. Vide si aucun écran n'en a.
QString primary(const QList<Output> &outputs);

// Écrans dans l'ordre du shell : l'écran principal d'abord (le premier
// si primary est absent de la liste), puis les autres dans leur ordre.
QStringList ordered(const QStringList &screens, const QString &primary);

} // namespace ScreenOrderLogic
