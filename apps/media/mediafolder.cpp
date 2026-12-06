#include "mediafolder.h"

#include "subtitlefile.h"

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QSet>
#include <QVariantMap>

#include <algorithm>

namespace {

bool isSubtitleName(const QString &name)
{
    static const QSet<QString> suffixes { "srt", "vtt", "ass", "ssa", "sub", "lrc" };
    return suffixes.contains(QFileInfo(name).suffix().toLower());
}

bool isPlaylistName(const QString &name)
{
    static const QSet<QString> suffixes { "m3u", "m3u8", "pls" };
    return suffixes.contains(QFileInfo(name).suffix().toLower());
}

// Un type MIME audio/* ou vidéo/*, ou une extension connue de FFmpeg
bool isAudioName(const QString &name)
{
    static const QSet<QString> suffixes {
        "mp3", "flac", "ogg", "oga", "opus", "m4a", "m4b", "aac", "wav", "wma", "aif", "aiff", "ape",
        "wv", "mka", "mpc", "amr", "ac3", "eac3", "dts", "caf", "au", "mid", "midi", "spx", "tta", "mp2",
        "ra", "weba", "alac", "dsf", "dff" };
    const QString suffix = QFileInfo(name).suffix().toLower();
    if (suffixes.contains(suffix))
        return true;
    if (suffix.isEmpty())
        return false;
    return QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension).name().startsWith(QStringLiteral("audio/"));
}

bool isVideoName(const QString &name)
{
    static const QSet<QString> suffixes {
        "mp4", "m4v", "mkv", "webm", "mov", "avi", "mpg", "mpeg", "mpe", "ogv", "ogm", "wmv", "flv", "f4v",
        "ts", "m2ts", "mts", "vob", "3gp", "3g2", "asf", "divx", "rm", "rmvb", "mxf", "qt", "gif", "wtv",
        "m2v", "mp2v", "dv", "y4m", "ivf" };
    const QString suffix = QFileInfo(name).suffix().toLower();
    if (suffixes.contains(suffix))
        return true;
    if (suffix.isEmpty())
        return false;
    return QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension).name().startsWith(QStringLiteral("video/"));
}

bool isMediaName(const QString &name)
{
    return isAudioName(name) || isVideoName(name);
}

bool isStream(const QUrl &url)
{
    static const QSet<QString> schemes { "http", "https", "rtsp", "rtmp", "mms", "mmsh", "udp", "rtp", "ftp", "sftp", "smb" };
    return schemes.contains(url.scheme().toLower());
}

// Lignes d'une liste de lecture M3U ou PLS : chemins relatifs au fichier
QList<QUrl> playlistEntries(const QFileInfo &file)
{
    QFile device(file.absoluteFilePath());
    if (!device.open(QIODevice::ReadOnly) || device.size() > 4 * 1024 * 1024)
        return {};
    const bool pls = file.suffix().compare(QStringLiteral("pls"), Qt::CaseInsensitive) == 0;
    QList<QUrl> result;
    for (const QString &raw : SubtitleFile::decode(device.readAll()).split(QLatin1Char('\n'))) {
        QString line = raw.trimmed();
        if (pls) {
            if (!line.startsWith(QStringLiteral("File"), Qt::CaseInsensitive) || !line.contains(QLatin1Char('=')))
                continue;
            line = line.mid(line.indexOf(QLatin1Char('=')) + 1).trimmed();
        } else if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const QUrl url = QUrl::fromUserInput(line, file.absolutePath(), QUrl::AssumeLocalFile);
        if (isStream(url))
            result << url;
        else if (url.isLocalFile() && isMediaName(url.fileName()) && QFileInfo(url.toLocalFile()).isFile())
            result << url;
    }
    return result;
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

QVariantList MediaFolder::entries(const QUrl &folder, const QString &filter, bool subtitles)
{
    QVariantList result;
    for (const QFileInfo &info : sorted(folder.toLocalFile())) {
        const QString name = info.fileName();
        if (!info.isDir() && !(subtitles ? isSubtitleName(name) : isMediaName(name) || isPlaylistName(name)))
            continue;
        if (!name.contains(filter, Qt::CaseInsensitive))
            continue;
        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("url"), QUrl::fromLocalFile(info.absoluteFilePath()) },
            { QStringLiteral("isDir"), info.isDir() },
            { QStringLiteral("isAudio"), !info.isDir() && isAudioName(name) },
            { QStringLiteral("isSubtitle"), !info.isDir() && isSubtitleName(name) },
        });
    }
    return result;
}

QList<QUrl> MediaFolder::expand(const QList<QUrl> &urls)
{
    QList<QUrl> result;
    for (const QUrl &url : urls) {
        if (isStream(url)) {
            result << url;
            continue;
        }
        const QFileInfo info(url.toLocalFile());
        if (info.isFile() && isPlaylistName(info.fileName())) {
            result << playlistEntries(info);
        } else if (info.isDir()) {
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
    if (isStream(url) && url.fileName().isEmpty())
        return url.host();
    return url.fileName();
}

QString MediaFolder::baseName(const QUrl &url)
{
    const QString file = name(url);
    return isStream(url) ? file : QFileInfo(file).completeBaseName();
}

bool MediaFolder::isSubtitle(const QUrl &url)
{
    return isSubtitleName(url.fileName());
}

QVariantList MediaFolder::subtitlesFor(const QUrl &media)
{
    QVariantList result;
    if (!media.isLocalFile())
        return result;
    const QFileInfo video(media.toLocalFile());
    const QString base = video.completeBaseName();
    for (const QFileInfo &info : QDir(video.absolutePath()).entryInfoList(QDir::Files, QDir::Name)) {
        if (!isSubtitleName(info.fileName()) || !info.completeBaseName().startsWith(base, Qt::CaseInsensitive))
            continue;
        // « film.fr.srt » → « fr »
        QString label = info.completeBaseName().mid(base.size()).remove(QRegularExpression(QStringLiteral("^[.\\-_ ]+")));
        if (label.isEmpty())
            label = info.suffix().toUpper();
        result.append(QVariantMap {
            { QStringLiteral("name"), label },
            { QStringLiteral("url"), QUrl::fromLocalFile(info.absoluteFilePath()) },
        });
    }
    return result;
}

QString MediaFolder::languageName(int language)
{
    if (language <= QLocale::AnyLanguage || language > QLocale::LastLanguage)
        return {};
    // Le nom natif de ces langues porte leur région par défaut
    switch (QLocale::Language(language)) {
    case QLocale::English:
        return QStringLiteral("English");
    case QLocale::Spanish:
        return QStringLiteral("español");
    case QLocale::Chinese:
        return QStringLiteral("中文");
    default:
        break;
    }
    const QString native = QLocale(QLocale::Language(language)).nativeLanguageName();
    return native.isEmpty() ? QLocale::languageToString(QLocale::Language(language)) : native;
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
