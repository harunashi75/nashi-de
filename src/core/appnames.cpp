#include "appnames.h"

#include "intentengine.h"

#include <QFile>

namespace AppNames
{
// Le fichier est lu ligne à ligne : KConfig range les clés traduites
// (« Keywords[ja] ») à part et ne les rend pas toutes
QStringList alternatives(const QString &desktopFilePath)
{
    QFile file(desktopFilePath);
    if (!file.open(QIODevice::ReadOnly))
        return {};

    QStringList names;
    bool entry = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            entry = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (!entry || equals <= 0)
            continue;
        const QString key = line.left(equals).trimmed();
        const QString value = line.mid(equals + 1).trimmed();
        // Name, GenericName (d'origine) ; Keywords et ses traductions
        if (key == QLatin1String("Name") || key == QLatin1String("GenericName"))
            names.append(value);
        else if (key == QLatin1String("Keywords") || key.startsWith(QLatin1String("Keywords[")))
            names += value.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    }

    QStringList folded;
    for (const QString &name : std::as_const(names)) {
        const QString clean = IntentEngine::fold(name.simplified());
        if (!clean.isEmpty() && !folded.contains(clean))
            folded.append(clean);
    }
    return folded;
}

bool matches(const QString &desktopFilePath, const QString &wanted)
{
    for (const QString &name : alternatives(desktopFilePath)) {
        if (name == wanted || (wanted.size() >= 3 && name.contains(wanted)))
            return true;
    }
    return false;
}
}
