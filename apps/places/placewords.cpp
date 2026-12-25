#include "placewords.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QLocale>
#include <QMimeDatabase>
#include <QStorageInfo>

namespace {

const QStringList archiveTypes {
    QStringLiteral("application/zip"), QStringLiteral("application/x-7z-compressed"),
    QStringLiteral("application/x-tar"), QStringLiteral("application/x-compressed-tar"),
    QStringLiteral("application/x-bzip-compressed-tar"), QStringLiteral("application/x-bzip2-compressed-tar"),
    QStringLiteral("application/x-xz-compressed-tar"), QStringLiteral("application/x-zstd-compressed-tar"),
    QStringLiteral("application/x-lzma-compressed-tar"), QStringLiteral("application/x-cpio"),
    QStringLiteral("application/vnd.rar"), QStringLiteral("application/x-rar"),
    QStringLiteral("application/x-xar"), QStringLiteral("application/x-iso9660-image"),
};

QMimeType mimeOf(const QString &name)
{
    return QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension);
}

bool isOneOf(const QMimeType &type, const QStringList &names)
{
    for (const auto &name : names) {
        if (type.inherits(name))
            return true;
    }
    return false;
}

} // namespace

bool PlaceWords::isArchive(const QString &name)
{
    const auto type = mimeOf(name);
    // Une image ISO est un disque à graver, pas une archive où entrer
    // Le type exact : un .ods, un .odt, un .docx ou un .epub « héritent » du
    // zip, mais ce sont des documents, à ouvrir et non à parcourir
    return archiveTypes.contains(type.name());
}

QString PlaceWords::kind(const QString &name, bool directory)
{
    if (directory)
        return QStringLiteral("lieu");
    if (isArchive(name))
        return QStringLiteral("archive");
    const auto type = mimeOf(name);
    const QString mime = type.name();
    if (isOneOf(type, {QStringLiteral("application/pdf"), QStringLiteral("application/postscript"),
                        QStringLiteral("image/vnd.djvu"), QStringLiteral("application/epub+zip")}))
        return QStringLiteral("page");
    if (mime.startsWith(u"image/"))
        return QStringLiteral("image");
    if (mime.startsWith(u"video/"))
        return QStringLiteral("film");
    if (mime.startsWith(u"audio/"))
        return QStringLiteral("son");
    if (mime == u"application/x-cd-image" || mime == u"application/x-raw-disk-image")
        return QStringLiteral("disque");
    if (type.inherits(QStringLiteral("text/plain")) || mime.startsWith(u"text/"))
        return QStringLiteral("code");
    return QStringLiteral("autre");
}

QString PlaceWords::band(const QString &name, bool directory)
{
    const QString what = kind(name, directory);
    if (what == u"lieu")
        return QStringLiteral("folders");
    if (what == u"image" || what == u"film")
        return QStringLiteral("pictures");
    if (what == u"page")
        return QStringLiteral("documents");
    // Du texte à lire, pas du code ni des réglages
    static const QStringList read {
        QStringLiteral("text/plain"), QStringLiteral("text/markdown"), QStringLiteral("text/csv"),
        QStringLiteral("application/rtf"), QStringLiteral("text/rtf"), QStringLiteral("application/msword"),
    };
    const QString mime = mimeOf(name).name();
    if (read.contains(mime) || mime.startsWith(u"application/vnd.oasis.opendocument.")
        || mime.startsWith(u"application/vnd.openxmlformats-officedocument.") || mime.startsWith(u"application/vnd.ms-"))
        return QStringLiteral("documents");
    return QStringLiteral("rest");
}

QString PlaceWords::kindWord(const QString &name, bool directory)
{
    const QString what = kind(name, directory);
    if (what == u"lieu")
        return tr("un dossier");
    if (what == u"archive")
        return tr("une archive");
    if (what == u"page")
        return tr("une page");
    if (what == u"image")
        return tr("une image");
    if (what == u"film")
        return tr("un film");
    if (what == u"son")
        return tr("un morceau");
    if (what == u"disque")
        return tr("une image disque");
    if (what == u"code")
        return tr("du texte");
    const QString comment = mimeOf(name).comment();
    return comment.isEmpty() ? tr("un fichier") : comment.left(1).toLower() + comment.mid(1);
}

QString PlaceWords::when(const QDateTime &time, const QDateTime &now)
{
    if (!time.isValid())
        return {};
    const QDateTime reference = now.isValid() ? now : QDateTime::currentDateTime();
    const qint64 seconds = time.secsTo(reference);
    const QLocale locale;
    if (seconds < 60)
        return tr("à l’instant");
    if (seconds < 3600)
        return tr("%1 min").arg(seconds / 60);
    const QDate day = time.date();
    const QDate today = reference.date();
    if (day == today)
        return tr("%1 h").arg(seconds / 3600);
    if (day == today.addDays(-1))
        return tr("hier");
    if (day > today.addDays(-7) && day < today)
        return locale.dayName(day.dayOfWeek(), QLocale::LongFormat);
    if (day.year() == today.year())
        return locale.monthName(day.month(), QLocale::LongFormat);
    return QString::number(day.year());
}

QString PlaceWords::moment(const QDateTime &time, const QDateTime &now)
{
    if (!time.isValid())
        return tr("sans date");
    const QDate day = time.date();
    const QDate today = now.date();
    if (day >= today)
        return tr("aujourd’hui");
    if (day == today.addDays(-1))
        return tr("hier");
    if (day > today.addDays(-7))
        return tr("cette semaine");
    if (day.year() != today.year())
        return QString::number(day.year());
    if (day.month() == today.month())
        return tr("ce mois-ci");
    return QLocale().standaloneMonthName(day.month(), QLocale::LongFormat);
}

int PlaceWords::count(const QUrl &folder)
{
    if (!folder.isLocalFile())
        return -1;
    const QDir dir(folder.toLocalFile());
    if (!dir.exists() || !dir.isReadable())
        return -1;
    return int(dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System).size());
}

QString PlaceWords::things(int count)
{
    if (count < 0)
        return {};
    if (count == 0)
        return tr("vide");
    return tr("%n chose(s)", nullptr, count);
}

QString PlaceWords::excerpt(const QUrl &file)
{
    const QString path = file.toLocalFile();
    // Un fichier ordinaire seulement : lire un tube nommé attendrait pour toujours
    if (path.isEmpty() || !QFileInfo(path).isFile() || !mimeOf(path).name().startsWith(u"text/"))
        return {};
    QFile text(path);
    if (!text.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(text.read(1200)).trimmed();
}

QString PlaceWords::free(const QUrl &folder)
{
    if (!folder.isLocalFile())
        return {};
    const QStorageInfo storage(folder.toLocalFile());
    if (!storage.isValid() || !storage.isReady())
        return {};
    return tr("%1 libres").arg(size(storage.bytesAvailable()));
}

QString PlaceWords::size(qint64 bytes)
{
    if (bytes < 0)
        return {};
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

QString PlaceWords::freeName(const QUrl &folder, const QString &base, const QString &extension)
{
    const QDir dir(folder.toLocalFile());
    QString name = base;
    for (int n = 2; QFileInfo::exists(dir.filePath(name + extension)); ++n)
        name = base + u' ' + QString::number(n);
    return name;
}

void PlaceWords::openBeside(const QUrl &folder)
{
    QProcess::startDetached(QCoreApplication::applicationFilePath(), {folder.toString()});
}
