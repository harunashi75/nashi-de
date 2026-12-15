#include "placelogic.h"

#include <QDir>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Un chemin sans « / » final ; la racine reste « / »
QString cleanPath(const QString &path)
{
    return path.isEmpty() ? QString() : QDir::cleanPath(path);
}

QString folded(const QString &text)
{
    QString result = text.normalized(QString::NormalizationForm_D).toLower();
    result.removeIf([](QChar c) { return c.unicode() >= 0x300 && c.unicode() <= 0x36f; });
    return result;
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
    return folded(name).contains(folded(filter));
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
