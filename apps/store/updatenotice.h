#pragma once

#include <QDateTime>
#include <QString>

// Quand et comment annoncer les mises à jour : une phrase, au plus une fois
// par semaine.
namespace UpdateNotice
{
// told : la dernière annonce ; invalide : jamais
bool due(int updates, const QDateTime &told, const QDateTime &now);
// « 12 mises à jour disponibles, dont le noyau »
QString text(int updates, bool kernel);
}
