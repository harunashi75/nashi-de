#include "readerfiles.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QMimeDatabase>
#include <QProcess>
#include <QStandardPaths>

namespace
{
using namespace Qt::StringLiterals;

const QStringList &subtitleSuffixes()
{
    static const QStringList suffixes { u"srt"_s, u"vtt"_s, u"ass"_s, u"ssa"_s, u"sub"_s };
    return suffixes;
}

QString fileKind(const QString &path)
{
    if (subtitleSuffixes().contains(QFileInfo(path).suffix().toLower()))
        return u"film"_s;
    static const QMimeDatabase mimes;
    const QMimeType type = mimes.mimeTypeForFile(path);
    if (type.inherits(u"application/pdf"_s))
        return u"page"_s;
    if (type.inherits(u"application/vnd.oasis.opendocument.spreadsheet"_s)
        || type.inherits(u"application/vnd.oasis.opendocument.text"_s))
        return u"workshop"_s;
    const QString name = type.name();
    if (name.startsWith("image/"_L1))
        return u"image"_s;
    if (name.startsWith("video/"_L1) || name.startsWith("audio/"_L1))
        return u"film"_s;
    return {};
}
}

ReaderFiles::ReaderFiles(QObject *parent)
    : QObject(parent)
{
}

QString ReaderFiles::kind(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QFileInfo info(path);
    if (!info.isDir())
        return fileKind(path);
    // Un dossier : ce qu'il contient le plus (photos ou musique, en général)
    int pages = 0, images = 0, films = 0;
    const QFileInfoList entries = QDir(path).entryInfoList(QDir::Files | QDir::Readable);
    for (int i = 0; i < entries.size() && i < 400; ++i) {
        const QString found = fileKind(entries.at(i).absoluteFilePath());
        pages += found == "page"_L1;
        images += found == "image"_L1;
        films += found == "film"_L1;
    }
    if (pages + images + films == 0)
        return {};
    if (images >= films && images >= pages)
        return u"image"_s;
    return films >= pages ? u"film"_s : u"page"_s;
}

QList<QUrl> ReaderFiles::others(const QList<QUrl> &urls, const QString &wanted)
{
    QList<QUrl> found;
    for (const QUrl &url : urls) {
        const QString what = kind(url);
        if (!what.isEmpty() && what != wanted)
            found.append(url);
    }
    return found;
}

QStringList ReaderFiles::patterns()
{
    return { u"*.pdf"_s, u"*.png"_s, u"*.jpg"_s, u"*.jpeg"_s, u"*.gif"_s, u"*.webp"_s, u"*.bmp"_s, u"*.tif"_s,
             u"*.tiff"_s, u"*.svg"_s, u"*.avif"_s, u"*.heic"_s, u"*.heif"_s, u"*.jxl"_s, u"*.mp4"_s, u"*.mkv"_s,
             u"*.webm"_s, u"*.mov"_s, u"*.avi"_s, u"*.mpg"_s, u"*.mpeg"_s, u"*.ogv"_s, u"*.mp3"_s, u"*.flac"_s,
             u"*.ogg"_s, u"*.opus"_s, u"*.m4a"_s, u"*.aac"_s, u"*.wav"_s };
}

void ReaderFiles::route(const QList<QUrl> &urls)
{
    if (!urls.isEmpty())
        emit openRequested(urls);
}

bool ReaderFiles::toWorkshop(const QList<QUrl> &urls)
{
    QStringList paths;
    for (const QUrl &url : urls)
        paths << (url.isLocalFile() ? url.toLocalFile() : url.toString());
    return !paths.isEmpty() && QProcess::startDetached(u"nashi-workshop"_s, paths);
}

// https://specifications.freedesktop.org/thumbnail-spec : le nom est le MD5
// de l'adresse, et l'image dit de quand date le fichier qu'elle montre
QUrl ReaderFiles::savedPreview(const QUrl &url)
{
    if (!url.isLocalFile())
        return {};
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    const QString name = QString::fromLatin1(QCryptographicHash::hash(url.toEncoded(), QCryptographicHash::Md5).toHex());
    const QString modified = QString::number(QFileInfo(url.toLocalFile()).lastModified().toSecsSinceEpoch());
    for (const char *size : { "large", "x-large", "xx-large", "normal" }) {
        const QString path = QStringLiteral("%1/thumbnails/%2/%3.png").arg(cache, QLatin1String(size), name);
        // QImageReader::text coupe ce nom à son premier « : »
        if (QFileInfo::exists(path) && QImage(path).text(QStringLiteral("Thumb::MTime")) == modified)
            return QUrl::fromLocalFile(path);
    }
    return {};
}

int ReaderFiles::count(const QUrl &folder)
{
    const QString path = folder.toLocalFile();
    // QDir("") désignerait le dossier courant
    return path.isEmpty() ? 0 : int(QDir(path).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size());
}
