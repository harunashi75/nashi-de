#include "filebrowser.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

FileBrowser::FileBrowser(QObject *parent)
    : QObject(parent)
{
}

QString FileBrowser::homePath() const
{
    return QDir::homePath();
}

QVariantList FileBrowser::places() const
{
    QVariantList result;
    const auto add = [&result](const QString &name, const QString &glyph, const QString &path) {
        if (!path.isEmpty() && QFileInfo(path).isDir())
            result.append(QVariantMap {{u"name"_s, name}, {u"glyph"_s, glyph}, {u"path"_s, path}});
    };
    const auto location = [](QStandardPaths::StandardLocation type) { return QStandardPaths::writableLocation(type); };
    add(tr("Accueil"), u"home"_s, QDir::homePath());
    add(tr("Bureau"), u"desktop"_s, location(QStandardPaths::DesktopLocation));
    add(tr("Documents"), u"documents"_s, location(QStandardPaths::DocumentsLocation));
    add(tr("Téléchargements"), u"download"_s, location(QStandardPaths::DownloadLocation));
    add(tr("Images"), u"pictures"_s, location(QStandardPaths::PicturesLocation));
    // Racine : donne aussi accès aux clés USB (/run/media)
    add(tr("Ordinateur"), u"drive"_s, u"/"_s);
    return result;
}

QVariantList FileBrowser::entries(const QString &folder, const QString &filter, bool showHidden,
                                  const QStringList &patterns) const
{
    QVariantList result;
    // QDir("") désignerait le dossier courant
    if (folder.isEmpty())
        return result;

    QList<QRegularExpression> wanted;
    for (const QString &pattern : patterns)
        wanted.append(QRegularExpression(QRegularExpression::wildcardToRegularExpression(pattern),
                                         QRegularExpression::CaseInsensitiveOption));

    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (showHidden)
        filters |= QDir::Hidden;
    const auto found = QDir(folder).entryInfoList(filters, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase | QDir::LocaleAware);
    for (const QFileInfo &info : found) {
        const QString name = info.fileName();
        if (!filter.isEmpty() && !name.contains(filter, Qt::CaseInsensitive))
            continue;
        if (!info.isDir() && !wanted.isEmpty()
            && std::none_of(wanted.cbegin(), wanted.cend(), [&name](const QRegularExpression &re) { return re.match(name).hasMatch(); }))
            continue;
        result.append(QVariantMap {{u"name"_s, name}, {u"path"_s, info.absoluteFilePath()}, {u"isDir"_s, info.isDir()}});
    }
    return result;
}

QString FileBrowser::parentFolder(const QString &path) const
{
    QDir directory(path);
    directory.cdUp();
    return directory.absolutePath();
}

bool FileBrowser::isDir(const QString &path) const
{
    return QFileInfo(path).isDir();
}

bool FileBrowser::exists(const QString &path) const
{
    return QFileInfo::exists(path);
}

QString FileBrowser::join(const QString &folder, const QString &name) const
{
    return QDir(folder).absoluteFilePath(name);
}

QUrl FileBrowser::fileUrl(const QString &path) const
{
    return QUrl::fromLocalFile(path);
}

QString FileBrowser::displayPath(const QString &path) const
{
    const QString home = QDir::homePath();
    if (path == home)
        return u"~"_s;
    if (path.startsWith(home + u'/'))
        return u'~' + path.mid(home.size());
    return path;
}
