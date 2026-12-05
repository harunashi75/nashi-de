#include "mediafolder.h"

#include <QCollator>
#include <QDir>
#include <QSet>
#include <QVariantMap>

#include <algorithm>

namespace {

bool isAudioName(const QString &name)
{
    static const QSet<QString> suffixes { "mp3", "flac", "ogg", "oga", "opus", "m4a", "aac", "wav", "wma" };
    return suffixes.contains(QFileInfo(name).suffix().toLower());
}

bool isMediaName(const QString &name)
{
    static const QSet<QString> video { "mp4", "m4v", "mkv", "webm", "mov", "avi", "mpg", "mpeg", "ogv", "wmv", "flv", "ts" };
    return isAudioName(name) || video.contains(QFileInfo(name).suffix().toLower());
}

// Dossiers d'abord, puis ordre naturel : piste2 avant piste10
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

}

QVariantList MediaFolder::entries(const QUrl &folder, const QString &filter)
{
    QVariantList result;
    for (const QFileInfo &info : sorted(folder.toLocalFile())) {
        const QString name = info.fileName();
        if (!info.isDir() && !isMediaName(name))
            continue;
        if (!name.contains(filter, Qt::CaseInsensitive))
            continue;
        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("url"), QUrl::fromLocalFile(info.absoluteFilePath()) },
            { QStringLiteral("isDir"), info.isDir() },
            { QStringLiteral("isAudio"), !info.isDir() && isAudioName(name) },
        });
    }
    return result;
}

QList<QUrl> MediaFolder::expand(const QList<QUrl> &urls)
{
    QList<QUrl> result;
    for (const QUrl &url : urls) {
        const QFileInfo info(url.toLocalFile());
        if (info.isDir()) {
            for (const QFileInfo &child : sorted(info.absoluteFilePath())) {
                if (child.isFile() && isMediaName(child.fileName()))
                    result << QUrl::fromLocalFile(child.absoluteFilePath());
            }
        } else if (info.isFile() && isMediaName(info.fileName())) {
            result << QUrl::fromLocalFile(info.absoluteFilePath());
        }
    }
    return result;
}

QString MediaFolder::name(const QUrl &url)
{
    return url.fileName();
}

QString MediaFolder::path(const QUrl &folder)
{
    return folder.toLocalFile();
}

QUrl MediaFolder::parentFolder(const QUrl &folder)
{
    QDir directory(folder.toLocalFile());
    directory.cdUp();
    return QUrl::fromLocalFile(directory.absolutePath());
}
