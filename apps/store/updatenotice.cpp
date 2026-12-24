#include "updatenotice.h"

#include <QCoreApplication>

namespace UpdateNotice
{
bool due(int updates, const QDateTime &told, const QDateTime &now)
{
    // Une horloge qui recule n'empêche pas l'annonce pour toujours
    return updates > 0 && (!told.isValid() || told > now || told.addDays(7) <= now);
}

QString text(int updates, bool kernel)
{
    return kernel ? QCoreApplication::translate("UpdateNotice", "%n mise(s) à jour disponible(s), dont le noyau", "", updates)
                  : QCoreApplication::translate("UpdateNotice", "%n mise(s) à jour disponible(s)", "", updates);
}
}
