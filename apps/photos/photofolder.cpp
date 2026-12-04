#include "photofolder.h"

#include <QCollator>
#include <QDir>
#include <QImageReader>
#include <QVariantMap>

#include <algorithm>

namespace {

// Selon les greffons Qt installés (webp, avif, heif, jxl…)
bool hasImageName(const QString &name)
{
    static const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    const QByteArray suffix = QFileInfo(name).suffix().toLower().toUtf8();
    // Qt PDF s'annonce aussi comme format d'image
    return !suffix.isEmpty() && suffix != "pdf" && formats.contains(suffix);
}

// Dossiers d'abord, puis ordre naturel : photo2 avant photo10
QFileInfoList sorted(const QString &folder)
{
    // QDir("") désignerait le dossier courant
    if (folder.isEmpty())
        return {};

    QFileInfoList found = QDir(folder).entryInfoList(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(found.begin(), found.end(), [&collator](const QFileInfo &a, const QFileInfo &b) {
        if (a.isDir() != b.isDir())
            return a.isDir();
        return collator.compare(a.fileName(), b.fileName()) < 0;
    });
    return found;
}

QList<QUrl> imagesIn(const QString &folder)
{
    QList<QUrl> result;
    for (const QFileInfo &info : sorted(folder)) {
        if (info.isFile() && hasImageName(info.fileName()))
            result << QUrl::fromLocalFile(info.absoluteFilePath());
    }
    return result;
}

}

QVariantList PhotoFolder::entries(const QUrl &folder, const QString &filter)
{
    QVariantList result;
    for (const QFileInfo &info : sorted(folder.toLocalFile())) {
        const QString name = info.fileName();
        if (!info.isDir() && !hasImageName(name))
            continue;
        if (!name.contains(filter, Qt::CaseInsensitive))
            continue;
        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("url"), QUrl::fromLocalFile(info.absoluteFilePath()) },
            { QStringLiteral("isDir"), info.isDir() },
        });
    }
    return result;
}

QList<QUrl> PhotoFolder::album(const QList<QUrl> &urls)
{
    if (urls.size() == 1) {
        const QFileInfo info(urls.first().toLocalFile());
        if (info.isDir())
            return imagesIn(info.absoluteFilePath());
        if (!isImage(urls.first()))
            return {};
        QList<QUrl> siblings = imagesIn(info.absolutePath());
        const QUrl opened = QUrl::fromLocalFile(info.absoluteFilePath());
        // Image cachée : absente de la liste du dossier
        if (!siblings.contains(opened))
            siblings.prepend(opened);
        return siblings;
    }

    QList<QUrl> result;
    for (const QUrl &url : urls) {
        if (isImage(url))
            result << url;
    }
    return result;
}

bool PhotoFolder::isImage(const QUrl &url)
{
    const QString local = url.toLocalFile();
    return QFileInfo(local).isFile() && hasImageName(local);
}

QString PhotoFolder::path(const QUrl &folder)
{
    return folder.toLocalFile();
}

QUrl PhotoFolder::parentFolder(const QUrl &folder)
{
    QDir directory(folder.toLocalFile());
    directory.cdUp();
    return QUrl::fromLocalFile(directory.absolutePath());
}
