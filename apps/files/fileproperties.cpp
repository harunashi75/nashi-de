#include "fileproperties.h"

#include <KFileItem>
#include <KIO/DirectorySizeJob>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>
#include <QStorageInfo>

#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

namespace {
// Décalage des trois bits rwx de chaque catégorie dans le mode Unix
int shiftFor(int who) { return 6 - 3 * who; }

QString formatDate(const QDateTime &date)
{
    return date.isValid() ? QLocale().toString(date, QLocale::ShortFormat) : QString();
}
}

FileProperties::~FileProperties() { stop(); }

void FileProperties::stop()
{
    if (m_sizeJob)
        m_sizeJob->kill();
    m_sizeJob = nullptr;
}

void FileProperties::load(const QList<QUrl> &urls)
{
    stop();
    m_path.clear();
    m_name = m_iconName = m_type = m_location = m_linkTarget = QString();
    m_modified = m_accessed = m_created = m_freeSpace = m_owner = m_group = QString();
    m_bytes = m_files = m_folders = 0;
    m_mode = -1;
    m_counting = m_incomplete = m_showContents = m_isDirectory = m_editable = false;

    KFileItemList items;
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            items.append(KFileItem(url));
    }
    if (items.isEmpty()) {
        emit changed();
        emit sizeChanged();
        return;
    }

    // adjusted() : un dossier désigné avec une barre finale garde son nom
    const QString first = items.first().url().adjusted(QUrl::StripTrailingSlash).toLocalFile();
    const QFileInfo info(first);
    m_location = info.absolutePath();
    const QStorageInfo storage(first);
    if (storage.isValid() && storage.bytesTotal() > 0) {
        m_freeSpace = tr("%1 libres sur %2").arg(QLocale().formattedDataSize(storage.bytesAvailable()),
                                                 QLocale().formattedDataSize(storage.bytesTotal()));
    }

    bool needsListing = items.size() > 1;
    if (items.size() == 1) {
        m_path = first;
        m_name = info.fileName().isEmpty() ? first : info.fileName();
        m_isDirectory = info.isDir() && !info.isSymLink();
        const QMimeType mime = QMimeDatabase().mimeTypeForFile(info);
        m_iconName = m_isDirectory ? QStringLiteral("inode-directory") : mime.iconName();
        m_type = mime.comment();
        if (info.isSymLink()) {
            m_type = tr("Lien vers : %1").arg(m_type);
            m_linkTarget = info.symLinkTarget();
        }
        m_modified = formatDate(info.lastModified());
        m_accessed = formatDate(info.lastRead());
        m_created = formatDate(info.birthTime());
        m_owner = info.owner();
        m_group = info.group();
        readMode();
        m_showContents = m_isDirectory;
        needsListing = m_isDirectory;
        if (!needsListing)
            m_bytes = info.size();
    } else {
        m_name = tr("%n élément(s)", "", int(items.size()));
        m_iconName = QStringLiteral("unknown");
        m_type = tr("Sélection multiple");
        m_showContents = true;
    }

    if (needsListing) {
        m_counting = true;
        auto *job = KIO::directorySize(items);
        job->setUiDelegate(nullptr);
        m_sizeJob = job;
        connect(job, &KJob::result, this, [this, job] {
            m_sizeJob = nullptr;
            m_counting = false;
            m_incomplete = job->error() != KJob::NoError;
            m_bytes = job->totalSize();
            m_files = job->totalFiles();
            m_folders = job->totalSubdirs();
            emit sizeChanged();
        });
    }
    emit changed();
    emit sizeChanged();
}

QString FileProperties::size() const
{
    if (m_counting)
        return tr("Calcul en cours…");
    const QLocale locale;
    QString text = locale.formattedDataSize(m_bytes);
    if (m_bytes >= 1024)
        text = tr("%1 (%2 octets)").arg(text, locale.toString(m_bytes));
    return m_incomplete ? tr("%1, calcul incomplet").arg(text) : text;
}

QString FileProperties::contents() const
{
    if (!m_showContents || m_counting)
        return {};
    return tr("Fichiers : %1 · Dossiers : %2").arg(m_files).arg(m_folders);
}

void FileProperties::readMode()
{
    struct stat status;
    // lstat : on ne modifie pas la cible d'un lien symbolique
    if (::lstat(QFile::encodeName(m_path).constData(), &status) != 0 || S_ISLNK(status.st_mode)) {
        m_mode = -1;
        m_editable = false;
        return;
    }
    m_mode = status.st_mode & 07777;
    m_editable = status.st_uid == ::getuid();
}

int FileProperties::access(Who who) const
{
    if (m_mode < 0)
        return -1;
    const int bits = m_mode >> shiftFor(who);
    return bits & 2 ? ReadWrite : bits & 4 ? ReadOnly : NoAccess;
}

bool FileProperties::executable() const { return m_mode >= 0 && (m_mode & 0111); }

void FileProperties::setAccess(Who who, int level)
{
    if (!m_editable || level < NoAccess || level > ReadWrite || level == access(who))
        return;
    const int shift = shiftFor(who);
    unsigned bits = level == ReadWrite ? 6 : level == ReadOnly ? 4 : 0;
    // Dossier : lire suppose de pouvoir le traverser ; fichier : x est conservé,
    // sauf si tout accès est retiré
    if (level != NoAccess)
        bits |= m_isDirectory ? 1 : (m_mode >> shift) & 1;
    applyMode((m_mode & ~(7u << shift)) | (bits << shift));
}

void FileProperties::setExecutable(bool value)
{
    if (!m_editable || m_isDirectory || value == executable())
        return;
    // Comme chmod +x : exécutable pour ceux qui peuvent lire, et le propriétaire
    const unsigned mode = value ? m_mode | 0100 | ((m_mode & 0444) >> 2) : m_mode & ~0111u;
    applyMode(mode);
}

void FileProperties::applyMode(unsigned mode)
{
    if (::chmod(QFile::encodeName(m_path).constData(), mode) != 0)
        emit failed(tr("Impossible de modifier les droits (%1).").arg(QString::fromLocal8Bit(std::strerror(errno))));
    readMode();
    emit changed();
}
