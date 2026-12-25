#include "placelogic.h"
#include "foldtext.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

// Un chemin sans « / » final ; la racine reste « / »
QString cleanPath(const QString &path)
{
    return path.isEmpty() ? QString() : QDir::cleanPath(path);
}

// La mémoire de cette session ; vide si elle n'existe pas
QByteArray sessionMemory()
{
    QFile file(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
               + QStringLiteral("/nashi/memory.json"));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

}

QString PlaceLogic::nameOf(const QUrl &url)
{
    return url.adjusted(QUrl::StripTrailingSlash).fileName();
}

QUrl PlaceLogic::parentOf(const QUrl &url)
{
    QUrl parent = url.adjusted(QUrl::StripTrailingSlash);
    const QString path = parent.path();
    const qsizetype slash = path.lastIndexOf(u'/');
    parent.setPath(slash <= 0 ? u"/"_s : path.left(slash));
    return parent;
}

QUrl PlaceLogic::fileUrl(const QString &path)
{
    return QUrl::fromLocalFile(path);
}

QString PlaceLogic::pathOf(const QUrl &url)
{
    return url.toLocalFile();
}

QVariantMap PlaceLogic::placeFor(const QUrl &folder, const QVariantList &places)
{
    if (!folder.isLocalFile())
        return {};
    const QString path = cleanPath(folder.toLocalFile());
    QString bestRoot;
    QString bestName;
    bool found = false;
    for (const QVariant &value : places) {
        const QVariantMap place = value.toMap();
        const QUrl url = place.value(u"url"_s).toUrl();
        if (!url.isLocalFile())
            continue;
        const QString root = cleanPath(url.toLocalFile());
        const bool inside = path == root || root == u"/" || path.startsWith(root + u'/');
        if (inside && (!found || root.size() > bestRoot.size())) {
            bestRoot = root;
            bestName = place.value(u"name"_s).toString();
            found = true;
        }
    }
    if (!found)
        return {};
    return { { u"name"_s, bestName }, { u"root"_s, QUrl::fromLocalFile(bestRoot) }, { u"atRoot"_s, path == bestRoot } };
}

QVariantList PlaceLogic::trail(const QUrl &folder, const QVariantList &places)
{
    QVariantList steps;
    if (!folder.isLocalFile())
        return steps;
    const QString path = cleanPath(folder.toLocalFile());
    QString walked;
    const QVariantMap place = placeFor(folder, places);
    if (!place.isEmpty()) {
        const QUrl root = place.value(u"root"_s).toUrl();
        steps.append(QVariantMap { { u"name"_s, place.value(u"name"_s) }, { u"url"_s, root } });
        walked = cleanPath(root.toLocalFile());
    }
    // Sous la racine, « / » ne doit pas se répéter
    if (walked == u"/")
        walked.clear();
    const QStringList rest = path.mid(walked.size()).split(u'/', Qt::SkipEmptyParts);
    for (const QString &part : rest) {
        walked += u'/' + part;
        steps.append(QVariantMap { { u"name"_s, part }, { u"url"_s, QUrl::fromLocalFile(walked) } });
    }
    return steps;
}

bool PlaceLogic::matches(const QString &name, const QString &filter)
{
    return Nashi::foldText(name).contains(Nashi::foldText(filter));
}

double PlaceLogic::driveFree(const QVariantMap &drive)
{
    double free = 0;
    bool known = false;
    for (const QVariant &value : drive.value(u"volumes"_s).toList()) {
        const QVariantMap volume = value.toMap();
        const double total = volume.value(u"total"_s).toDouble();
        if (volume.value(u"mounted"_s).toBool() && total > 0) {
            free += total - volume.value(u"used"_s).toDouble();
            known = true;
        }
    }
    return known ? free : -1;
}

QVariantList PlaceLogic::openableVolumes(const QVariantMap &drive)
{
    QVariantList result;
    for (const QVariant &value : drive.value(u"volumes"_s).toList()) {
        const QVariantMap volume = value.toMap();
        if (volume.value(u"hasFilesystem"_s).toBool() && !volume.value(u"hidden"_s).toBool()
            && volume.value(u"usage"_s).toString() == u"filesystem")
            result.append(volume);
    }
    return result;
}

QVariantMap PlaceLogic::pick(const QList<int> &selected, int anchor, int row, bool extend, bool toggle)
{
    QSet<int> selection;
    if (toggle)
        selection = QSet<int>(selected.cbegin(), selected.cend());
    if (extend) {
        if (anchor < 0)
            anchor = row;
        for (int i = std::min(anchor, row); i <= std::max(anchor, row); ++i)
            selection.insert(i);
    } else {
        anchor = row;
        if (toggle && selection.contains(row))
            selection.remove(row);
        else
            selection.insert(row);
    }
    QList<int> rows(selection.cbegin(), selection.cend());
    std::sort(rows.begin(), rows.end());
    QVariantList list;
    for (int r : std::as_const(rows))
        list.append(r);
    return { { u"rows"_s, list }, { u"anchor"_s, anchor } };
}

QList<int> PlaceLogic::shifted(const QList<int> &rows, int first, int count)
{
    QList<int> result;
    for (const int row : rows) {
        if (row < first)
            result.append(row);
        else if (count > 0 || row >= first - count)
            result.append(row + count);
    }
    return result;
}

QList<int> PlaceLogic::visits(const QByteArray &memory, const QStringList &folders)
{
    QList<int> result(folders.size(), 0);
    QHash<QString, int> places;
    for (int i = 0; i < folders.size(); ++i)
        places.insert(folders.at(i), i);
    const QJsonArray entries = QJsonDocument::fromJson(memory).object().value(QLatin1String("entries")).toArray();
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        const QString kind = entry.value(QLatin1String("kind")).toString();
        if (kind != u"folder" && kind != u"file")
            continue;
        // La chose, puis chaque dossier qui la contient
        QString path = entry.value(QLatin1String("target")).toString();
        while (path.size() > 1) {
            if (const auto place = places.constFind(path); place != places.cend()) {
                ++result[*place];
                break;
            }
            path.truncate(path.lastIndexOf(u'/'));
        }
    }
    return result;
}

QVariantMap PlaceLogic::visitsOf(const QList<QUrl> &folders)
{
    QVariantMap result;
    const QByteArray memory = sessionMemory();
    if (memory.isEmpty())
        return result;
    QStringList paths;
    for (const QUrl &folder : folders)
        paths.append(folder.toLocalFile());
    const QList<int> counts = visits(memory, paths);
    for (int i = 0; i < counts.size(); ++i)
        result.insert(folders.at(i).toString(), counts.at(i));
    return result;
}

QStringList PlaceLogic::often(const QByteArray &memory, const QString &folder, const QDateTime &now)
{
    // Deux semaines plus tard, une visite compte moitié moins
    constexpr double HalfLife = 14 * 24 * 3600;

    struct Use {
        int times = 0;
        double weight = 0;
    };
    QHash<QString, Use> uses;
    const QString clean = cleanPath(folder);
    const QString inside = clean.endsWith(u'/') ? clean : clean + u'/';
    const QJsonArray entries = QJsonDocument::fromJson(memory).object().value(QLatin1String("entries")).toArray();
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        const QString kind = entry.value(QLatin1String("kind")).toString();
        const QString target = entry.value(QLatin1String("target")).toString();
        if ((kind != u"folder" && kind != u"file") || !target.startsWith(inside) || target.size() == inside.size())
            continue;
        const QDateTime last = QDateTime::fromString(entry.value(QLatin1String("last")).toString(), Qt::ISODate);
        if (!last.isValid())
            continue;
        const qsizetype end = target.indexOf(u'/', inside.size());
        Use &use = uses[end < 0 ? target : target.left(end)];
        ++use.times;
        use.weight += std::exp2(-std::max<double>(0, last.secsTo(now)) / HalfLife);
    }
    QStringList result;
    for (auto use = uses.cbegin(); use != uses.cend(); ++use) {
        if (use->times >= 2)
            result.append(use.key());
    }
    std::sort(result.begin(), result.end(), [&uses](const QString &a, const QString &b) {
        const double first = uses.value(a).weight;
        const double second = uses.value(b).weight;
        return first != second ? first > second : a < b;
    });
    return result;
}

QList<QUrl> PlaceLogic::oftenIn(const QUrl &folder)
{
    QList<QUrl> result;
    if (!folder.isLocalFile())
        return result;
    const QStringList paths = often(sessionMemory(), folder.toLocalFile(), QDateTime::currentDateTime());
    for (const QString &path : paths)
        result.append(QUrl::fromLocalFile(path));
    return result;
}
