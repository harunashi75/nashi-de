#include "pathresolve.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QStandardPaths>
#include <QStringList>

#include "intentengine.h"

using namespace Qt::StringLiterals;

namespace {

// Descend dans « base » élément par élément ; chaque élément est cherché tel
// quel, puis sans tenir compte des majuscules ni des accents
QString walk(const QString &base, const QStringList &parts)
{
    QString path = base;
    for (const QString &part : parts) {
        if (part == u"."_s)
            continue;
        const QString exact = QDir::cleanPath(path + u'/' + part);
        if (QFileInfo::exists(exact)) {
            path = exact;
            continue;
        }
        const QString wanted = IntentEngine::fold(part);
        const QStringList names = QDir(path).entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
        QString found;
        for (const QString &name : names) {
            if (IntentEngine::fold(name) == wanted) {
                found = name;
                break;
            }
        }
        if (found.isEmpty())
            return {};
        path = QDir::cleanPath(path + u'/' + found);
    }
    return path;
}

// parts[0] est un dossier connu du dossier personnel, ou un nom qui s'y trouve
QString fromHome(const QString &home, const QStringList &parts)
{
    if (parts.isEmpty())
        return {};
    const QString known = PathResolve::standardFolder(IntentEngine::fold(parts.first()));
    if (!known.isEmpty()) {
        const QString path = walk(known, parts.mid(1));
        if (!path.isEmpty())
            return path;
    }
    return walk(home, parts);
}

}

QString PathResolve::standardFolder(const QString &folded)
{
    static const QHash<QString, QStandardPaths::StandardLocation> known {
        { u"downloads"_s, QStandardPaths::DownloadLocation }, { u"download"_s, QStandardPaths::DownloadLocation },
        { u"telechargements"_s, QStandardPaths::DownloadLocation },
        { u"documents"_s, QStandardPaths::DocumentsLocation },
        { u"pictures"_s, QStandardPaths::PicturesLocation }, { u"images"_s, QStandardPaths::PicturesLocation },
        { u"photos"_s, QStandardPaths::PicturesLocation },
        { u"music"_s, QStandardPaths::MusicLocation }, { u"musique"_s, QStandardPaths::MusicLocation },
        { u"videos"_s, QStandardPaths::MoviesLocation },
        { u"desktop"_s, QStandardPaths::DesktopLocation }, { u"bureau"_s, QStandardPaths::DesktopLocation },
        { u"home"_s, QStandardPaths::HomeLocation }, { u"dossier personnel"_s, QStandardPaths::HomeLocation },
        { u"maison"_s, QStandardPaths::HomeLocation },
    };
    return known.contains(folded) ? QStandardPaths::writableLocation(known.value(folded)) : QString();
}

QString PathResolve::resolve(const QString &text, const QString &home)
{
    QString wanted = text.trimmed();
    if (wanted.isEmpty())
        return {};
    if (wanted == u"~"_s || wanted.startsWith(u"~/"_s))
        wanted = home + wanted.mid(1);

    const bool absolute = wanted.startsWith(u'/');
    if (absolute && QFileInfo::exists(wanted))
        return QDir::cleanPath(wanted);

    const QStringList parts = wanted.split(u'/', Qt::SkipEmptyParts);
    if (!absolute)
        return fromHome(home, parts);

    // Chemin absolu approximatif : « /home/downloads/archnashi ». On le prend
    // d'abord depuis la racine (casse et accents près), puis on retire ses
    // premiers éléments un à un
    const QString exact = walk(u"/"_s, parts);
    if (!exact.isEmpty())
        return exact;
    for (qsizetype from = 1; from < parts.size(); ++from) {
        const QString path = fromHome(home, parts.mid(from));
        if (!path.isEmpty())
            return path;
    }
    return {};
}
