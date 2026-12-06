#include "archivesession.h"

#include <QCollator>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QLocale>
#include <QSet>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>

using namespace Qt::StringLiterals;
using ArchiveBackend::Entry;

ArchiveSession::ArchiveSession(QObject *parent)
    : QObject(parent)
    , m_ticker(new QTimer(this))
{
    m_ticker->setInterval(100);
    connect(m_ticker, &QTimer::timeout, this, [this] {
        const qint64 expected = m_expected->load();
        const double value = expected > 0 ? std::clamp(double(m_done->load()) / double(expected), 0.0, 1.0) : -1;
        if (value != m_progress) {
            m_progress = value;
            emit progressChanged();
        }
    });
}

ArchiveSession::~ArchiveSession()
{
    m_cancel->store(true);
    waitIdle(3000);
}

QString ArchiveSession::archiveName() const
{
    return QFileInfo(m_path).fileName();
}

QVariantList ArchiveSession::formats() const
{
    QVariantList list;
    for (const auto &format : ArchiveBackend::formats())
        list.append(QVariantMap {{u"id"_s, format.id}, {u"label"_s, format.label}, {u"extension"_s, format.extension}});
    return list;
}

QString ArchiveSession::sizeText(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeSIFormat);
}

QUrl ArchiveSession::fileUrl(const QString &path)
{
    return QUrl::fromLocalFile(path);
}

bool ArchiveSession::looksLikeArchive(const QUrl &url)
{
    return url.isLocalFile() && ArchiveBackend::isArchiveName(url.fileName());
}

template<typename T>
void ArchiveSession::inBackground(std::function<T(const std::atomic_bool *)> work, std::function<void(T)> then)
{
    auto *watcher = new QFutureWatcher<T>(this);
    connect(watcher, &QFutureWatcher<T>::finished, this, [watcher, then] {
        watcher->deleteLater();
        then(watcher->result());
    });
    auto cancel = m_cancel;
    watcher->setFuture(QtConcurrent::run([work, cancel] { return work(cancel.get()); }));
}

void ArchiveSession::begin(const QString &text)
{
    m_cancel->store(false);
    m_done->store(0);
    m_expected->store(0);
    m_progress = -1;
    m_busy = true;
    m_busyText = text;
    m_ticker->start();
    emit busyChanged();
    emit progressChanged();
}

void ArchiveSession::finish()
{
    m_ticker->stop();
    m_busy = false;
    m_progress = -1;
    emit busyChanged();
    emit progressChanged();
}

bool ArchiveSession::waitIdle(int msecs)
{
    QElapsedTimer timer;
    timer.start();
    while (m_busy && timer.elapsed() < msecs)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    return !m_busy;
}

void ArchiveSession::open(const QUrl &url, const QString &password)
{
    if (m_busy || !url.isLocalFile())
        return;
    const QString path = QFileInfo(url.toLocalFile()).absoluteFilePath();
    begin(tr("Ouverture de %1…").arg(QFileInfo(path).fileName()));
    inBackground<ArchiveBackend::Listing>(
        [path, password](const std::atomic_bool *) { return ArchiveBackend::list(path, password); },
        [this, url, path, password](ArchiveBackend::Listing listing) {
            finish();
            if (!listing.error.isEmpty()) {
                if (listing.needsPassword) {
                    m_pendingOpen = url;
                    m_retry = [this, url](const QString &pw) { open(url, pw); };
                    emit passwordRequested();
                    if (!password.isEmpty())
                        emit failed(tr("Mot de passe incorrect."));
                    return;
                }
                emit failed(tr("Impossible d’ouvrir « %1 » : %2").arg(QFileInfo(path).fileName(), listing.error));
                return;
            }
            m_path = path;
            m_password = password;
            m_folder.clear();
            apply(listing);
            emit archiveChanged();
        });
}

void ArchiveSession::retryWithPassword(const QString &password)
{
    if (m_retry && !m_busy) {
        m_password = password;
        const auto retry = m_retry;
        retry(password);
    }
}

void ArchiveSession::apply(const ArchiveBackend::Listing &listing)
{
    m_entries = listing.entries;
    m_needsPassword = listing.needsPassword;
    m_fileCount = 0;
    m_totalSize = 0;
    for (const Entry &entry : m_entries) {
        if (!entry.isDir) {
            ++m_fileCount;
            m_totalSize += entry.size;
        }
    }
    rebuildRows();
    emit passwordChanged();
}

void ArchiveSession::rebuildRows()
{
    struct Row {
        QString name, path;
        bool isDir = false;
        qint64 size = 0;
        int count = 0;
        QDateTime modified;
    };
    QHash<QString, Row> rows;
    const QString prefix = m_folder.isEmpty() ? QString() : m_folder + u'/';
    for (const Entry &entry : m_entries) {
        if (!entry.path.startsWith(prefix) || entry.path == m_folder)
            continue;
        const QString rest = entry.path.mid(prefix.size());
        const int slash = rest.indexOf(u'/');
        const QString name = slash < 0 ? rest : rest.left(slash);
        Row &row = rows[name];
        row.name = name;
        row.path = prefix + name;
        // Dossier sans entrée propre dans l'archive : déduit de ses fichiers
        if (slash >= 0 || entry.isDir) {
            row.isDir = true;
            if (slash >= 0 && !entry.isDir) {
                row.size += entry.size;
                ++row.count;
            }
            if (slash < 0)
                row.modified = entry.modified;
        } else {
            row.size = entry.size;
            row.modified = entry.modified;
        }
    }
    QList<Row> sorted = rows.values();
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(sorted.begin(), sorted.end(), [&collator](const Row &a, const Row &b) {
        return a.isDir != b.isDir ? a.isDir : collator.compare(a.name, b.name) < 0;
    });
    m_rows.clear();
    for (const Row &row : sorted) {
        m_rows.append(QVariantMap {
            {u"name"_s, row.name},
            {u"path"_s, row.path},
            {u"isDir"_s, row.isDir},
            {u"size"_s, row.size},
            {u"sizeText"_s, row.isDir ? tr("%n élément(s)", nullptr, row.count) : sizeText(row.size)},
            {u"modified"_s, row.modified.isValid() ? QLocale().toString(row.modified, QLocale::ShortFormat) : QString()},
        });
    }
    emit folderChanged();
}

void ArchiveSession::closeArchive()
{
    if (m_busy)
        return;
    m_path.clear();
    m_password.clear();
    m_entries.clear();
    m_folder.clear();
    m_rows.clear();
    m_fileCount = 0;
    m_totalSize = 0;
    m_needsPassword = false;
    m_retry = nullptr;
    emit archiveChanged();
    emit folderChanged();
    emit passwordChanged();
}

void ArchiveSession::enter(const QString &folder)
{
    if (!hasArchive())
        return;
    m_folder = folder;
    rebuildRows();
}

void ArchiveSession::up()
{
    const int slash = m_folder.lastIndexOf(u'/');
    enter(slash < 0 ? QString() : m_folder.left(slash));
}

void ArchiveSession::extractHere()
{
    if (!hasArchive())
        return;
    extract(QUrl::fromLocalFile(QFileInfo(m_path).absolutePath()), {}, true);
}

void ArchiveSession::extract(const QUrl &destination, const QStringList &paths, bool subfolder)
{
    if (m_busy || !hasArchive() || !destination.isLocalFile())
        return;
    QString target = destination.toLocalFile();
    const QString archive = m_path;
    const QString password = m_password;

    // Un seul dossier à la racine : inutile d'en ajouter un autre autour
    QSet<QString> roots;
    for (const Entry &entry : m_entries)
        roots.insert(entry.path.section(u'/', 0, 0));
    const bool single = roots.size() == 1
        && std::any_of(m_entries.cbegin(), m_entries.cend(), [&roots](const Entry &entry) {
               return entry.path == *roots.cbegin() ? entry.isDir : entry.path.startsWith(*roots.cbegin() + u'/');
           });
    if (subfolder && paths.isEmpty() && !single) {
        const QString base = ArchiveBackend::baseName(QFileInfo(archive).fileName());
        QString name = base;
        for (int n = 2; QFileInfo::exists(target + u'/' + name); ++n)
            name = base + u' ' + QString::number(n);
        target += u'/' + name;
    }
    if (!QDir().mkpath(target)) {
        emit failed(tr("Impossible de créer le dossier « %1 ».").arg(target));
        return;
    }

    qint64 expected = 0;
    for (const Entry &entry : m_entries) {
        if (!entry.isDir && (paths.isEmpty() || std::any_of(paths.cbegin(), paths.cend(), [&entry](const QString &path) {
                                 return entry.path == path || entry.path.startsWith(path + u'/');
                             })))
            expected += entry.size;
    }
    begin(tr("Extraction…"));
    m_expected->store(expected);
    auto counter = m_done;
    m_retry = [this, destination, paths, subfolder](const QString &) { extract(destination, paths, subfolder); };
    inBackground<ArchiveBackend::Outcome>(
        [archive, target, paths, password, counter](const std::atomic_bool *cancel) {
            return ArchiveBackend::extract(archive, target, paths, password, cancel,
                                           [counter](qint64 bytes) { counter->store(bytes); });
        },
        [this, target](ArchiveBackend::Outcome outcome) {
            finish();
            if (outcome.cancelled) {
                emit failed(tr("Extraction annulée."));
                return;
            }
            if (!outcome.error.isEmpty()) {
                if (outcome.needsPassword) {
                    m_needsPassword = true;
                    emit passwordChanged();
                    emit passwordRequested();
                }
                emit failed(outcome.needsPassword ? tr("Cette archive demande un mot de passe.") : outcome.error);
                return;
            }
            QString message = tr("%n fichier(s) extrait(s).", nullptr, outcome.written);
            if (outcome.skipped > 0)
                message += u' ' + tr("%n déjà présent(s) ou refusé(s), laissé(s) intact(s).", nullptr, outcome.skipped);
            emit done(message, QUrl::fromLocalFile(target));
        });
}

void ArchiveSession::stage(const QList<QUrl> &urls)
{
    bool added = false;
    for (const QUrl &url : urls) {
        const QString path = url.isLocalFile() ? QFileInfo(url.toLocalFile()).absoluteFilePath() : QString();
        if (path.isEmpty() || m_staged.contains(path))
            continue;
        m_staged.append(path);
        added = true;
    }
    if (added)
        emit stagedChanged();
}

void ArchiveSession::unstage(int index)
{
    if (index >= 0 && index < m_staged.size()) {
        m_staged.removeAt(index);
        emit stagedChanged();
    }
}

void ArchiveSession::clearStaged()
{
    if (!m_staged.isEmpty()) {
        m_staged.clear();
        emit stagedChanged();
    }
}

QString ArchiveSession::suggestedName() const
{
    if (m_staged.isEmpty())
        return tr("Archive");
    if (m_staged.size() == 1)
        return QFileInfo(m_staged.first()).completeBaseName().isEmpty() ? QFileInfo(m_staged.first()).fileName()
                                                                         : QFileInfo(m_staged.first()).completeBaseName();
    return QFileInfo(m_staged.first()).absoluteDir().dirName();
}

void ArchiveSession::createArchive(const QUrl &folder, const QString &name, const QString &format)
{
    if (m_busy || m_staged.isEmpty() || !folder.isLocalFile())
        return;
    const QString title = name.trimmed();
    if (title.isEmpty() || title.contains(u'/') || title == u"."_s || title == u".."_s) {
        emit failed(tr("Choisissez un nom d’archive sans « / »."));
        return;
    }
    QString extension = u".zip"_s;
    for (const auto &candidate : ArchiveBackend::formats()) {
        if (candidate.id == format)
            extension = candidate.extension;
    }
    const QString file = title.endsWith(extension, Qt::CaseInsensitive) ? title : title + extension;
    const QString output = QDir(folder.toLocalFile()).filePath(file);
    const QStringList sources = m_staged;

    begin(tr("Création de %1…").arg(file));
    auto counter = m_done;
    auto expected = m_expected;
    inBackground<ArchiveBackend::Outcome>(
        [output, sources, counter, expected](const std::atomic_bool *cancel) {
            qint64 total = 0;
            for (const QString &source : sources) {
                const QFileInfo info(source);
                if (info.isFile())
                    total += info.size();
                else if (info.isDir()) {
                    QDirIterator it(source, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
                    while (it.hasNext() && !cancel->load()) {
                        it.next();
                        total += it.fileInfo().size();
                    }
                }
            }
            expected->store(total);
            return ArchiveBackend::create(output, sources, cancel, [counter](qint64 bytes) { counter->store(bytes); });
        },
        [this, output, folder](ArchiveBackend::Outcome outcome) {
            finish();
            if (outcome.cancelled) {
                emit failed(tr("Création annulée."));
                return;
            }
            if (!outcome.error.isEmpty()) {
                emit failed(outcome.error);
                return;
            }
            clearStaged();
            emit done(tr("« %1 » est prête.").arg(QFileInfo(output).fileName()), folder);
            open(QUrl::fromLocalFile(output));
        });
}

void ArchiveSession::cancel()
{
    m_cancel->store(true);
}
