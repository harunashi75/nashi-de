#include "archivebackend.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

#include <archive.h>
#include <archive_entry.h>

#include <memory>

#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{
struct ReadDeleter {
    void operator()(archive *a) const { archive_read_free(a); }
};
struct WriteDeleter {
    void operator()(archive *a) const { archive_write_free(a); }
};
using ReadPtr = std::unique_ptr<archive, ReadDeleter>;
using WritePtr = std::unique_ptr<archive, WriteDeleter>;

constexpr size_t BlockSize = 64 * 1024;

QString text(archive *a)
{
    const char *message = archive_error_string(a);
    return message ? QString::fromUtf8(message) : QString();
}

bool mentionsPassword(const QString &message)
{
    return message.contains(u"passphrase"_s, Qt::CaseInsensitive) || message.contains(u"password"_s, Qt::CaseInsensitive)
        || message.contains(u"encrypted"_s, Qt::CaseInsensitive);
}

// Noms en UTF-8 : certains zip anciens n'ont pas d'indication de codage
QString entryPath(archive_entry *entry)
{
    const char *utf8 = archive_entry_pathname_utf8(entry);
    QString path = utf8 ? QString::fromUtf8(utf8) : QString::fromLocal8Bit(archive_entry_pathname(entry));
    while (path.startsWith(u"./"_s))
        path.remove(0, 2);
    while (path.endsWith(u'/'))
        path.chop(1);
    return path;
}

ReadPtr openForReading(const QString &file, const QString &password, QString *error)
{
    ReadPtr a(archive_read_new());
    archive_read_support_filter_all(a.get());
    archive_read_support_format_all(a.get());
    // Un .gz ou .xz seul : un fichier. Pas pour n'importe quel fichier,
    // sinon tout texte passerait pour une archive.
    static const QStringList single = {u".gz"_s, u".xz"_s, u".bz2"_s, u".zst"_s, u".lz"_s, u".lzma"_s, u".z"_s};
    if (std::any_of(single.cbegin(), single.cend(), [&file](const QString &suffix) { return file.endsWith(suffix, Qt::CaseInsensitive); }))
        archive_read_support_format_raw(a.get());
    archive_read_set_options(a.get(), "hdrcharset=UTF-8");
    if (!password.isEmpty())
        archive_read_add_passphrase(a.get(), password.toUtf8().constData());
    if (archive_read_open_filename(a.get(), QFile::encodeName(file).constData(), BlockSize) != ARCHIVE_OK) {
        *error = text(a.get());
        return nullptr;
    }
    return a;
}

bool selected(const QString &path, const QStringList &only)
{
    if (only.isEmpty())
        return true;
    for (const QString &wanted : only) {
        if (path == wanted || path.startsWith(wanted + u'/'))
            return true;
    }
    return false;
}

bool formatFor(archive *a, const QString &name)
{
    const QString lower = name.toLower();
    const auto tar = [&](int (*filter)(archive *)) {
        return archive_write_set_format_pax_restricted(a) == ARCHIVE_OK && (!filter || filter(a) == ARCHIVE_OK);
    };
    if (lower.endsWith(u".zip"_s))
        return archive_write_set_format_zip(a) == ARCHIVE_OK && archive_write_set_options(a, "zip:compression=deflate") == ARCHIVE_OK;
    if (lower.endsWith(u".7z"_s))
        return archive_write_set_format_7zip(a) == ARCHIVE_OK;
    if (lower.endsWith(u".tar.gz"_s) || lower.endsWith(u".tgz"_s))
        return tar(archive_write_add_filter_gzip);
    if (lower.endsWith(u".tar.xz"_s) || lower.endsWith(u".txz"_s))
        return tar(archive_write_add_filter_xz);
    if (lower.endsWith(u".tar.zst"_s))
        return tar(archive_write_add_filter_zstd);
    if (lower.endsWith(u".tar.bz2"_s) || lower.endsWith(u".tbz2"_s))
        return tar(archive_write_add_filter_bzip2);
    if (lower.endsWith(u".tar"_s))
        return tar(nullptr);
    return false;
}

const QStringList extensions = {u".tar.gz"_s, u".tar.xz"_s, u".tar.zst"_s, u".tar.bz2"_s, u".tgz"_s, u".txz"_s,
                                u".tbz2"_s, u".zip"_s, u".7z"_s, u".rar"_s, u".tar"_s, u".iso"_s, u".cpio"_s,
                                u".gz"_s, u".xz"_s, u".bz2"_s, u".zst"_s, u".jar"_s, u".apk"_s, u".cbz"_s,
                                u".deb"_s, u".rpm"_s, u".appimage"_s};
}

namespace ArchiveBackend
{
bool isUnsafePath(const QString &path)
{
    if (path.startsWith(u'/') || path.startsWith(u'\\'))
        return true;
    const auto parts = path.split(u'/');
    return std::any_of(parts.cbegin(), parts.cend(), [](const QString &part) { return part == u".."_s; })
        || (path.contains(u'\\') && path.split(u'\\').contains(u".."_s));
}

QList<Format> formats()
{
    return {
        {u"zip"_s, QCoreApplication::translate("ArchiveBackend", "Zip (compatible partout)"), u".zip"_s},
        {u"tar.gz"_s, u"Tar + gzip"_s, u".tar.gz"_s},
        {u"tar.xz"_s, QCoreApplication::translate("ArchiveBackend", "Tar + xz (plus petit)"), u".tar.xz"_s},
        {u"tar.zst"_s, QCoreApplication::translate("ArchiveBackend", "Tar + zstd (rapide)"), u".tar.zst"_s},
        {u"7z"_s, u"7-Zip"_s, u".7z"_s},
    };
}

QString baseName(const QString &fileName)
{
    const QString lower = fileName.toLower();
    for (const QString &extension : extensions) {
        if (lower.endsWith(extension) && fileName.size() > extension.size())
            return fileName.left(fileName.size() - extension.size());
    }
    return QFileInfo(fileName).completeBaseName();
}

bool isArchiveName(const QString &fileName)
{
    const QString lower = fileName.toLower();
    return std::any_of(extensions.cbegin(), extensions.cend(),
                       [&lower](const QString &extension) { return lower.endsWith(extension); });
}

Listing list(const QString &file, const QString &password)
{
    Listing result;
    ReadPtr a = openForReading(file, password, &result.error);
    if (!a) {
        result.needsPassword = mentionsPassword(result.error);
        return result;
    }
    archive_entry *entry = nullptr;
    int status;
    while ((status = archive_read_next_header(a.get(), &entry)) == ARCHIVE_OK || status == ARCHIVE_WARN) {
        Entry item;
        item.path = entryPath(entry);
        if (item.path.isEmpty())
            continue;
        item.isDir = archive_entry_filetype(entry) == AE_IFDIR;
        item.size = archive_entry_size_is_set(entry) ? archive_entry_size(entry) : 0;
        item.encrypted = archive_entry_is_encrypted(entry) > 0 || archive_entry_is_data_encrypted(entry) > 0;
        if (archive_entry_mtime_is_set(entry))
            item.modified = QDateTime::fromSecsSinceEpoch(archive_entry_mtime(entry));
        result.entries.append(item);
        archive_read_data_skip(a.get());
    }
    if (status != ARCHIVE_EOF) {
        result.error = text(a.get());
        result.needsPassword = mentionsPassword(result.error);
        result.entries.clear();
    } else if (password.isEmpty()) {
        result.needsPassword = std::any_of(result.entries.cbegin(), result.entries.cend(),
                                           [](const Entry &listed) { return listed.encrypted && !listed.isDir; });
    }
    return result;
}

Outcome extract(const QString &file, const QString &destination, const QStringList &only, const QString &password,
                const std::atomic_bool *cancel, const Progress &progress)
{
    Outcome outcome;
    ReadPtr in = openForReading(file, password, &outcome.error);
    if (!in) {
        outcome.needsPassword = mentionsPassword(outcome.error);
        return outcome;
    }
    WritePtr out(archive_write_disk_new());
    // Jamais de chemin absolu, de « .. » ni de lien qui sorte du dossier ;
    // les fichiers existants restent intacts
    archive_write_disk_set_options(out.get(), ARCHIVE_EXTRACT_TIME | ARCHIVE_EXTRACT_PERM
                                       | ARCHIVE_EXTRACT_SECURE_NODOTDOT | ARCHIVE_EXTRACT_SECURE_SYMLINKS
                                       | ARCHIVE_EXTRACT_NO_OVERWRITE);
    archive_write_disk_set_standard_lookup(out.get());

    // Chemin réel : la vérification des liens de libarchive refuse tout lien
    // sur le chemin, y compris ceux de la destination elle-même
    const QDir target(QFileInfo(destination).canonicalFilePath());
    qint64 done = 0;
    archive_entry *entry = nullptr;
    int status;
    while ((status = archive_read_next_header(in.get(), &entry)) == ARCHIVE_OK || status == ARCHIVE_WARN) {
        if (cancel && cancel->load()) {
            outcome.cancelled = true;
            return outcome;
        }
        const QString path = entryPath(entry);
        if (path.isEmpty() || !selected(path, only))
            continue;
        if (isUnsafePath(path)) {
            ++outcome.skipped;
            continue;
        }
        const QByteArray full = QFile::encodeName(target.filePath(path));
        archive_entry_set_pathname(entry, full.constData());
        // Un lien dur vise un nom de l'archive : le même dossier de destination
        if (const char *hard = archive_entry_hardlink(entry)) {
            const QString link = QString::fromUtf8(hard);
            if (isUnsafePath(link)) {
                ++outcome.skipped;
                continue;
            }
            archive_entry_set_hardlink(entry, QFile::encodeName(target.filePath(link)).constData());
        }
        // Évite de créer un fichier avec les droits d'un setuid
        archive_entry_set_perm(entry, archive_entry_perm(entry) & 0777);

        // Un fichier déjà là n'est jamais écrasé
        if (archive_entry_filetype(entry) != AE_IFDIR && QFileInfo::exists(QFile::decodeName(full))) {
            ++outcome.skipped;
            archive_read_data_skip(in.get());
            continue;
        }
        if (archive_write_header(out.get(), entry) < ARCHIVE_WARN) {
            outcome.error = text(out.get());
            return outcome;
        }
        // Une extraction interrompue ne laisse pas un fichier à moitié écrit
        // (que la suivante prendrait pour un fichier déjà présent)
        const bool regular = archive_entry_filetype(entry) == AE_IFREG;
        const QString partial = QFile::decodeName(full);
        const auto discard = [&] {
            if (regular)
                QFile::remove(partial);
        };
        if (archive_entry_size(entry) > 0) {
            int result;
            const void *block;
            size_t length;
            la_int64_t offset;
            while ((result = archive_read_data_block(in.get(), &block, &length, &offset)) == ARCHIVE_OK) {
                if (archive_write_data_block(out.get(), block, length, offset) < ARCHIVE_WARN) {
                    outcome.error = text(out.get());
                    discard();
                    return outcome;
                }
                done += static_cast<qint64>(length);
                if (progress)
                    progress(done);
                if (cancel && cancel->load()) {
                    outcome.cancelled = true;
                    discard();
                    return outcome;
                }
            }
            if (result != ARCHIVE_EOF) {
                outcome.error = text(in.get());
                outcome.needsPassword = mentionsPassword(outcome.error);
                discard();
                return outcome;
            }
        }
        if (archive_write_finish_entry(out.get()) < ARCHIVE_WARN) {
            outcome.error = text(out.get());
            discard();
            return outcome;
        }
        ++outcome.written;
    }
    if (status != ARCHIVE_EOF) {
        outcome.error = text(in.get());
        outcome.needsPassword = mentionsPassword(outcome.error);
    }
    return outcome;
}

namespace
{
// Ajoute un fichier, un dossier ou un lien ; `name` est le chemin dans l'archive
bool addEntry(archive *out, const QFileInfo &info, const QString &name, qint64 &done, const Progress &progress,
              const std::atomic_bool *cancel, QString *error)
{
    std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry(archive_entry_new(), archive_entry_free);
    const QByteArray stored = name.toUtf8();
    archive_entry_set_pathname_utf8(entry.get(), stored.constData());
    archive_entry_set_mtime(entry.get(), info.lastModified().toSecsSinceEpoch(), 0);
    archive_entry_set_perm(entry.get(), info.isDir() ? 0755 : (info.isExecutable() ? 0755 : 0644));

    QFile file(info.absoluteFilePath());
    if (info.isSymLink()) {
        archive_entry_set_filetype(entry.get(), AE_IFLNK);
        // La cible telle qu'écrite (souvent relative), pas son chemin absolu
        QByteArray target(4096, Qt::Uninitialized);
        const ssize_t length = ::readlink(QFile::encodeName(info.absoluteFilePath()).constData(), target.data(), target.size());
        target.truncate(length > 0 ? length : 0);
        archive_entry_set_symlink(entry.get(), target.constData());
        archive_entry_set_size(entry.get(), 0);
    } else if (info.isDir()) {
        archive_entry_set_filetype(entry.get(), AE_IFDIR);
        archive_entry_set_size(entry.get(), 0);
    } else if (info.isFile()) {
        if (!file.open(QIODevice::ReadOnly)) {
            *error = QObject::tr("Lecture impossible : %1").arg(info.absoluteFilePath());
            return false;
        }
        archive_entry_set_filetype(entry.get(), AE_IFREG);
        archive_entry_set_size(entry.get(), info.size());
    } else {
        return true; // socket, périphérique : ignoré
    }

    if (archive_write_header(out, entry.get()) < ARCHIVE_WARN) {
        *error = text(out);
        return false;
    }
    if (file.isOpen()) {
        QByteArray buffer(static_cast<qsizetype>(BlockSize), Qt::Uninitialized);
        qint64 left = info.size();
        while (left > 0) {
            if (cancel && cancel->load())
                return false;
            const qint64 got = file.read(buffer.data(), std::min<qint64>(left, buffer.size()));
            if (got <= 0) {
                *error = QObject::tr("Lecture impossible : %1").arg(info.absoluteFilePath());
                return false;
            }
            if (archive_write_data(out, buffer.constData(), static_cast<size_t>(got)) < 0) {
                *error = text(out);
                return false;
            }
            left -= got;
            done += got;
            if (progress)
                progress(done);
        }
    }
    return true;
}
}

Outcome create(const QString &output, const QStringList &sources, const std::atomic_bool *cancel,
               const Progress &progress)
{
    Outcome outcome;
    if (sources.isEmpty()) {
        outcome.error = QObject::tr("Aucun fichier à ajouter.");
        return outcome;
    }
    if (QFileInfo::exists(output)) {
        outcome.error = QObject::tr("« %1 » existe déjà.").arg(QFileInfo(output).fileName());
        return outcome;
    }
    WritePtr out(archive_write_new());
    if (!formatFor(out.get(), output)) {
        outcome.error = QObject::tr("Format d’archive non pris en charge : %1").arg(QFileInfo(output).fileName());
        return outcome;
    }
    // Écrit à côté puis renomme : jamais d'archive à moitié écrite sous son nom
    const QString partial = output + u".part"_s;
    QFile::remove(partial);
    if (archive_write_open_filename(out.get(), QFile::encodeName(partial).constData()) != ARCHIVE_OK) {
        outcome.error = text(out.get());
        return outcome;
    }

    qint64 done = 0;
    const auto fail = [&] {
        out.reset();
        QFile::remove(partial);
        return outcome;
    };
    for (const QString &source : sources) {
        const QFileInfo root(source);
        if (!root.exists() && !root.isSymLink()) {
            outcome.error = QObject::tr("Introuvable : %1").arg(source);
            return fail();
        }
        const QDir parent = root.absoluteDir();
        const auto add = [&](const QFileInfo &info) {
            if (cancel && cancel->load()) {
                outcome.cancelled = true;
                return false;
            }
            if (info.absoluteFilePath() == QFileInfo(partial).absoluteFilePath())
                return true;
            if (!addEntry(out.get(), info, parent.relativeFilePath(info.absoluteFilePath()), done, progress, cancel,
                          &outcome.error))
                return false;
            ++outcome.written;
            return true;
        };
        if (!add(root))
            return fail();
        if (root.isDir() && !root.isSymLink()) {
            QDirIterator it(root.absoluteFilePath(), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                            QDirIterator::Subdirectories);
            while (it.hasNext()) {
                it.next();
                if (!add(it.fileInfo()))
                    return fail();
            }
        }
        if (outcome.cancelled)
            return fail();
    }
    if (archive_write_close(out.get()) != ARCHIVE_OK) {
        outcome.error = text(out.get());
        return fail();
    }
    out.reset();
    if (!QFile::rename(partial, output)) {
        outcome.error = QObject::tr("Impossible d’écrire « %1 ».").arg(QFileInfo(output).fileName());
        QFile::remove(partial);
    }
    return outcome;
}
}
