#pragma once

#include <QDir>
#include <QString>

namespace Nashi {

// « ~/Documents » plutôt que « /home/moi/Documents ». La barre compte :
// « /home/moi2 » n'est pas chez « /home/moi »
inline QString homeRelative(const QString &path, const QString &home = QDir::homePath())
{
    if (path == home)
        return QStringLiteral("~");
    return path.startsWith(home + QLatin1Char('/')) ? QLatin1Char('~') + path.mid(home.size()) : path;
}

}
