#include "directorymodel.h"
#include "foldtext.h"
#include "placewords.h"
#include "filelocation.h"

#include <KIO/Job>
#include <KIO/PreviewJob>
#include "collation.h"
#include <QFileInfo>
#include <QDir>
#include <QLocale>
#include <QMap>
#include <QMimeDatabase>
#include <QSet>
#include <QStandardPaths>
#include <QPixmap>

#include <algorithm>
#include <utility>

namespace {

// Icône des dossiers personnels XDG ; « folder » pour les autres
QString folderIcon(const QString &path)
{
    static const std::pair<QStandardPaths::StandardLocation, const char *> places[] = {
        // Accueil en premier : un dossier XDG désactivé pointe sur lui
        { QStandardPaths::HomeLocation, "user-home" },
        { QStandardPaths::DesktopLocation, "user-desktop" },
        { QStandardPaths::DocumentsLocation, "folder-documents" },
        { QStandardPaths::DownloadLocation, "folder-download" },
        { QStandardPaths::MusicLocation, "folder-music" },
        { QStandardPaths::PicturesLocation, "folder-pictures" },
        { QStandardPaths::MoviesLocation, "folder-videos" },
        { QStandardPaths::PublicShareLocation, "folder-publicshare" },
        { QStandardPaths::TemplatesLocation, "folder-templates" },
    };
    for (const auto &[location, icon] : places) {
        if (path == QStandardPaths::writableLocation(location))
            return QString::fromLatin1(icon);
    }
    return QStringLiteral("folder");
}
enum Role { FileName = Qt::UserRole + 1, FileUrl, IsDirectory, IconName, SizeLabel, DateLabel, FilePreview, ModifiedTime, ByteCount };
const QLocale displayLocale(QLocale::French, QLocale::France);

}

DirectoryModel::DirectoryModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_files.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_files.sort(0);
    m_refresh.setSingleShot(true);
    connect(&m_refresh, &QTimer::timeout, this, &DirectoryModel::refresh);
    connect(this, &QAbstractItemModel::modelReset, this, &DirectoryModel::countChanged);
    connect(this, &QAbstractItemModel::rowsInserted, this, &DirectoryModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &DirectoryModel::countChanged);

    // QFileSystemModel parcourt le disque sur un thread de travail. On
    // projette uniquement les enfants du dossier de cette vue sur la grille.
    const auto scheduleRefresh = [this] { m_refresh.start(); };
    connect(&m_files, &QFileSystemModel::directoryLoaded, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::rowsInserted, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::rowsRemoved, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::layoutChanged, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::dataChanged, this, scheduleRefresh);

    m_lister.setAutoErrorHandlingEnabled(false);
    m_lister.setShowHiddenFiles(true);
    connect(&m_lister, &KCoreDirLister::newItems, this, scheduleRefresh);
    connect(&m_lister, &KCoreDirLister::itemsDeleted, this, scheduleRefresh);
    connect(&m_lister, &KCoreDirLister::refreshItems, this, scheduleRefresh);
    connect(&m_lister, &KCoreDirLister::completed, this, scheduleRefresh);
    connect(&m_lister, &KCoreDirLister::jobError, this, [this](KIO::Job *job) {
        if (!local())
            emit failed(job->errorString());
    });
    connect(&m_lister, &KCoreDirLister::redirection, this, [this](const QUrl &from, const QUrl &to) {
        if (from == m_folder && isNetworkLocation(to)) {
            m_history[m_position] = to;
            m_folder = to;
            m_startOver = true;
            refresh();
            emit locationChanged();
        }
    });

    m_previewDelay.setSingleShot(true);
    m_previewDelay.setInterval(35);
    connect(&m_previewDelay, &QTimer::timeout, this, &DirectoryModel::startPreviews);
}

DirectoryModel::~DirectoryModel() { clearPreviews(); }

QUrl DirectoryModel::folder() const { return m_folder; }
QString DirectoryModel::path() const { return local() ? m_folder.toLocalFile() : m_folder.toDisplayString(); }
QString DirectoryModel::title() const
{
    if (inTrash())
        return tr("Corbeille");
    if (!local() && m_folder.path() == QStringLiteral("/"))
        return m_folder.host();
    return path() == QDir::rootPath() ? path() : m_folder.fileName();
}
bool DirectoryModel::inTrash() const { return m_folder.scheme() == QStringLiteral("trash"); }
bool DirectoryModel::local() const { return m_folder.isLocalFile(); }
bool DirectoryModel::canGoBack() const { return m_position > 0; }
bool DirectoryModel::canGoForward() const { return m_position + 1 < m_history.size(); }
bool DirectoryModel::canGoUp() const { return !m_folder.isEmpty() && m_folder.path() != QDir::rootPath(); }
QString DirectoryModel::search() const { return m_search; }
bool DirectoryModel::showHidden() const { return m_files.filter().testFlag(QDir::Hidden); }
DirectoryModel::SortColumn DirectoryModel::sortColumn() const { return m_sortColumn; }
bool DirectoryModel::sortDescending() const { return m_sortDescending; }

void DirectoryModel::sortBy(SortColumn column, bool descending)
{
    if (column == m_sortColumn && descending == m_sortDescending)
        return;
    m_sortColumn = column;
    m_sortDescending = descending;
    m_startOver = true;
    refresh();
    emit sortChanged();
}

void DirectoryModel::setSearch(const QString &text)
{
    if (text == m_search)
        return;
    m_search = text;
    m_searchKey = Nashi::foldText(text.trimmed());
    m_startOver = true;
    refresh();
    emit searchChanged();
}

void DirectoryModel::setShowHidden(bool show)
{
    if (show == showHidden())
        return;
    auto filters = m_files.filter();
    filters.setFlag(QDir::Hidden, show);
    m_files.setFilter(filters);
    refresh();
    emit showHiddenChanged();
}

bool DirectoryModel::readableDirectory(const QString &path)
{
    const QFileInfo info(path);
    return info.isDir() && info.isReadable() && info.isExecutable();
}

bool DirectoryModel::openFolder(const QUrl &url)
{
    QUrl destination = url;
    if (url.isLocalFile() && isFileLocation(url)) {
        const QString path = QDir::cleanPath(url.toLocalFile());
        if (!readableDirectory(path)) {
            emit failed(tr("Impossible d’ouvrir le dossier « %1 ».").arg(path));
            return false;
        }
        destination = QUrl::fromLocalFile(path);
    } else if (url.scheme() == QStringLiteral("trash") && url.isValid()
               && url.authority().isEmpty() && url.path().startsWith(QLatin1Char('/'))) {
        destination = url.adjusted(QUrl::NormalizePathSegments | QUrl::RemoveQuery | QUrl::RemoveFragment);
        if (destination.path() != QDir::rootPath())
            destination = destination.adjusted(QUrl::StripTrailingSlash);
    } else if (isNetworkLocation(url)) {
        destination = url.adjusted(QUrl::NormalizePathSegments | QUrl::StripTrailingSlash);
        if (destination.path().isEmpty())
            destination.setPath(QStringLiteral("/"));
    } else {
        return false;
    }
    if (destination == m_folder)
        return true;

    m_history.resize(m_position + 1);
    m_history.append(destination);
    m_position = m_history.size() - 1;
    applyLocation(destination);
    return true;
}

bool DirectoryModel::openPath(const QString &text)
{
    if (text.contains(QStringLiteral("://")) || text.startsWith(QStringLiteral("trash:/"))) {
        if (openFolder(QUrl(text)))
            return true;
        const auto scheme = QUrl(text).scheme();
        if (scheme != QStringLiteral("file"))
            emit failed(tr("Adresse invalide. Utilisez smb://serveur/partage ou sftp://utilisateur@serveur/dossier."));
        return false;
    }

    QString destination = text;
    if (destination == QStringLiteral("~") || destination.startsWith(QStringLiteral("~/")))
        destination.replace(0, 1, QDir::homePath());
    if ((inTrash() && QDir::isRelativePath(destination)) || isNetworkLocation(m_folder)) {
        if (text.startsWith(QLatin1Char('~')))
            return openFolder(QUrl::fromLocalFile(destination));
        auto url = m_folder;
        url.setPath(QDir::cleanPath(destination.startsWith(QLatin1Char('/')) ? destination
                              : m_folder.path() + QLatin1Char('/') + destination), QUrl::DecodedMode);
        return openFolder(url);
    }
    if (QDir::isRelativePath(destination))
        destination = QDir(m_folder.toLocalFile()).absoluteFilePath(destination);
    return openFolder(QUrl::fromLocalFile(destination));
}

void DirectoryModel::goBack() { goToHistory(m_position - 1); }
void DirectoryModel::goForward() { goToHistory(m_position + 1); }

void DirectoryModel::goUp()
{
    if (!canGoUp())
        return;
    openPath(QStringLiteral(".."));
}

void DirectoryModel::reload()
{
    if (!local() && !m_folder.isEmpty()) {
        m_lister.openUrl(m_folder, KCoreDirLister::Reload);
    } else if (m_folder.isLocalFile()) {
        m_files.setRootPath(QString());
        m_files.setRootPath(m_folder.toLocalFile());
        refresh();
    }
}

void DirectoryModel::forgetMount(const QUrl &mount, const QUrl &fallback)
{
    const QString root = mount.toLocalFile();
    const QString prefix = root + QLatin1Char('/');
    const auto onMount = [&](const QUrl &url) {
        return url.isLocalFile() && (url.toLocalFile() == root || url.toLocalFile().startsWith(prefix));
    };
    const bool currentRemoved = onMount(m_folder);
    const auto previousCount = m_history.size();
    for (qsizetype index = m_history.size(); index > 0;) {
        --index;
        if (onMount(m_history.at(index))) {
            m_history.removeAt(index);
            if (index <= m_position)
                --m_position;
        }
    }
    if (currentRemoved) {
        const QUrl safeFolder = !onMount(fallback) && readableDirectory(fallback.toLocalFile())
            ? fallback : QUrl::fromLocalFile(QDir::rootPath());
        m_history.insert(++m_position, safeFolder);
        applyLocation(safeFolder);
    } else if (m_history.size() != previousCount) {
        emit locationChanged();
    }
}

void DirectoryModel::goToHistory(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    const QUrl destination = m_history.at(index);
    if (destination.isLocalFile() && !readableDirectory(destination.toLocalFile())) {
        emit failed(tr("Le dossier « %1 » n’est plus accessible.").arg(destination.toLocalFile()));
        m_history.removeAt(index);
        if (index < m_position)
            --m_position;
        emit locationChanged();
        return;
    }
    m_position = index;
    applyLocation(destination);
}

void DirectoryModel::applyLocation(const QUrl &folder)
{
    clearPreviews();
    const QUrl previous = m_folder;
    m_folder = folder;
    if (!local()) {
        m_lister.openUrl(m_folder);
    } else {
        if (!previous.isEmpty() && !previous.isLocalFile())
            m_lister.forgetDirs(previous);
        m_files.setRootPath(m_folder.toLocalFile());
    }
    m_startOver = true;
    if (m_search.isEmpty())
        refresh();
    else
        setSearch(QString());
    emit locationChanged();
}

void DirectoryModel::refresh()
{
    QList<Entry> entries;
    if (!local()) {
        const auto items = m_lister.itemsForDir(m_folder);
        entries.reserve(items.size());
        for (const auto &item : items) {
            if (!inTrash() && (!isNetworkLocation(item.url()) || (!showHidden() && item.isHidden())))
                continue;
            const QString name = item.text();
            if (m_searchKey.isEmpty() || Nashi::foldText(name).contains(m_searchKey))
                entries.append({item.url(), name, item.isDir(), item.iconName(),
                                item.isDir() ? -1 : qint64(item.size()), item.time(KFileItem::ModificationTime)});
        }
    } else if (m_folder.isLocalFile()) {
        const QModelIndex root = m_files.index(m_folder.toLocalFile());
        const int rows = root.isValid() ? m_files.rowCount(root) : 0;
        entries.reserve(rows);
        for (int row = 0; row < rows; ++row) {
            const QFileInfo info = m_files.fileInfo(m_files.index(row, 0, root));
            if (m_searchKey.isEmpty() || Nashi::foldText(info.fileName()).contains(m_searchKey))
                entries.append({QUrl::fromLocalFile(info.absoluteFilePath()), info.fileName(), info.isDir(), {},
                                info.isDir() ? -1 : info.size(), info.lastModified()});
        }
    }

    QCollator names = Nashi::collator();
    std::sort(entries.begin(), entries.end(), [&](const Entry &first, const Entry &second) {
        if (first.directory != second.directory)
            return first.directory;
        if (m_sortColumn == Size && first.bytes != second.bytes)
            return m_sortDescending ? first.bytes > second.bytes : first.bytes < second.bytes;
        if (m_sortColumn == Modified && first.modified != second.modified)
            return m_sortDescending ? first.modified > second.modified : first.modified < second.modified;
        if (m_sortColumn == Type) {
            const int typeOrder = names.compare(QFileInfo(first.name).suffix(), QFileInfo(second.name).suffix());
            if (typeOrder != 0)
                return m_sortDescending ? typeOrder > 0 : typeOrder < 0;
        }
        const int nameOrder = names.compare(first.name, second.name);
        if (nameOrder != 0)
            return m_sortColumn == Name && m_sortDescending ? nameOrder > 0 : nameOrder < 0;
        return first.url.toEncoded() < second.url.toEncoded();
    });

    const bool startOver = std::exchange(m_startOver, false);
    if (entries == m_entries)
        return;
    // Avant les rangées, pour qu'elles naissent à la bonne largeur
    const bool pictures = local() && std::any_of(entries.cbegin(), entries.cend(), [](const Entry &entry) {
        return !entry.directory && PlaceWords::kind(entry.name, false) == QLatin1String("image");
    });
    if (pictures != m_hasPictures) {
        m_hasPictures = pictures;
        emit picturesChanged();
    }
    if (!startOver) {
        updateEntries(entries);
        return;
    }
    beginResetModel();
    m_entries = std::move(entries);
    indexRows();
    endResetModel();
}

void DirectoryModel::indexRows()
{
    m_rows.clear();
    m_rows.reserve(m_entries.size());
    for (int row = 0; row < m_entries.size(); ++row)
        m_rows.insert(m_entries.at(row).url, row);
}

bool DirectoryModel::staysInPlace(const Entry &before, const Entry &after) const
{
    if (before.url != after.url || before.name != after.name || before.directory != after.directory)
        return false;
    return (m_sortColumn != Size || before.bytes == after.bytes)
        && (m_sortColumn != Modified || before.modified == after.modified);
}

// Les rangées qui restent gardent leur ordre, puisque rien de ce qui les
// trie n'a changé : retirer les autres, puis insérer les nouvelles, suffit
void DirectoryModel::updateEntries(const QList<Entry> &entries)
{
    QHash<QUrl, int> wanted;
    wanted.reserve(entries.size());
    for (int row = 0; row < entries.size(); ++row)
        wanted.insert(entries.at(row).url, row);
    const auto stays = [&](const Entry &entry) {
        const int row = wanted.value(entry.url, -1);
        return row >= 0 && staysInPlace(entry, entries.at(row));
    };

    // Par le bas, pour que les numéros du dessus restent justes
    for (int last = m_entries.size() - 1; last >= 0; --last) {
        if (stays(m_entries.at(last)))
            continue;
        int first = last;
        while (first > 0 && !stays(m_entries.at(first - 1)))
            --first;
        beginRemoveRows({}, first, last);
        m_entries.remove(first, last - first + 1);
        indexRows();
        endRemoveRows();
        last = first;
    }

    for (int row = 0; row < entries.size(); ++row) {
        if (row < m_entries.size() && m_entries.at(row).url == entries.at(row).url) {
            if (m_entries.at(row) == entries.at(row))
                continue;
            m_entries[row] = entries.at(row);
            emit dataChanged(index(row, 0), index(row, 0));
            continue;
        }
        // Jusqu'à la prochaine rangée déjà là
        int last = row;
        while (last + 1 < entries.size()
               && (row >= m_entries.size() || entries.at(last + 1).url != m_entries.at(row).url))
            ++last;
        beginInsertRows({}, row, last);
        m_entries.insert(row, last - row + 1, Entry());
        std::copy(entries.cbegin() + row, entries.cbegin() + last + 1, m_entries.begin() + row);
        indexRows();
        endInsertRows();
        row = last;
    }
}

bool DirectoryModel::Entry::operator==(const Entry &other) const
{
    return url == other.url && name == other.name && directory == other.directory && icon == other.icon
        && bytes == other.bytes && modified == other.modified;
}

bool DirectoryModel::Preview::matches(const Entry &entry) const
{
    return bytes == entry.bytes && modified == entry.modified;
}

bool DirectoryModel::hasPictures() const { return m_hasPictures; }

int DirectoryModel::rowForUrl(const QUrl &url) const { return m_rows.value(url, -1); }

void DirectoryModel::requestPreview(const QUrl &url)
{
    const int row = rowForUrl(url);
    if (row < 0 || !url.isLocalFile() || m_entries.at(row).directory)
        return;
    const auto &entry = m_entries.at(row);
    if (const auto *preview = m_previews.object(url); preview && preview->matches(entry))
        return;
    const auto inFlight = m_previewInFlight.constFind(url);
    if (inFlight != m_previewInFlight.cend() && inFlight->matches(entry))
        return;
    m_pendingPreviews.insert(url);
    if (!m_previewJob && !m_previewDelay.isActive())
        m_previewDelay.start();
}

void DirectoryModel::cancelPreviewRequest(const QUrl &url)
{
    m_pendingPreviews.remove(url);
}

void DirectoryModel::startPreviews()
{
    KFileItemList items;
    while (!m_pendingPreviews.isEmpty() && items.size() < 24) {
        const auto pending = m_pendingPreviews.begin();
        const QUrl url = *pending;
        m_pendingPreviews.erase(pending);
        const int row = rowForUrl(url);
        if (row < 0)
            continue;
        const auto &entry = m_entries.at(row);
        items.append(KFileItem(url));
        m_previewInFlight.insert(url, {entry.bytes, entry.modified, {}});
    }
    if (items.isEmpty())
        return;

    // Sans liste, KIO ne sait que les images : pas les pages ni les films
    const QStringList plugins = KIO::PreviewJob::defaultPlugins();
    m_previewJob = KIO::filePreview(items, QSize(256, 256), &plugins);
    connect(m_previewJob, &KIO::PreviewJob::gotPreview, this, [this](const KFileItem &item, const QPixmap &preview) {
        storePreview(item.url(), preview.toImage());
    });
    connect(m_previewJob, &KIO::PreviewJob::failed, this, [this](const KFileItem &item) {
        storePreview(item.url(), {});
    });
    connect(m_previewJob, &KJob::result, this, [this] {
        m_previewJob = nullptr;
        m_previewInFlight.clear();
        if (!m_pendingPreviews.isEmpty())
            m_previewDelay.start();
    });
}

void DirectoryModel::storePreview(const QUrl &url, const QImage &image)
{
    const auto requested = m_previewInFlight.constFind(url);
    const int row = rowForUrl(url);
    if (requested == m_previewInFlight.cend() || (row >= 0 && !requested->matches(m_entries.at(row))))
        return;
    m_previews.insert(url, new Preview{requested->bytes, requested->modified, image},
                      1 + image.sizeInBytes() / 1024);
    if (row >= 0)
        emit dataChanged(index(row, 0), index(row, 0), {FilePreview});
}

void DirectoryModel::clearPreviews()
{
    m_previewDelay.stop();
    if (m_previewJob) {
        disconnect(m_previewJob, nullptr, this, nullptr);
        m_previewJob->kill(KJob::Quietly);
        m_previewJob = nullptr;
    }
    m_pendingPreviews.clear();
    m_previewInFlight.clear();
    m_previews.clear();
}

int DirectoryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariantList DirectoryModel::stars(int folders, int files) const
{
    QVariantList result;
    QList<const Entry *> recent;
    for (const Entry &entry : m_entries) {
        if (!entry.directory)
            recent.append(&entry);
        else if (result.size() < folders)
            result.append(QVariantMap{ { QStringLiteral("url"), entry.url }, { QStringLiteral("name"), entry.name },
                                       { QStringLiteral("directory"), true },
                                       { QStringLiteral("modified"), entry.modified.toMSecsSinceEpoch() } });
    }
    const qsizetype count = std::min<qsizetype>(files, recent.size());
    std::partial_sort(recent.begin(), recent.begin() + count, recent.end(),
        [](const Entry *a, const Entry *b) { return a->modified > b->modified; });
    for (qsizetype i = 0; i < count; ++i) {
        const Entry &entry = *recent.at(i);
        result.append(QVariantMap{ { QStringLiteral("url"), entry.url }, { QStringLiteral("name"), entry.name },
                                   { QStringLiteral("directory"), false },
                                   { QStringLiteral("modified"), entry.modified.toMSecsSinceEpoch() } });
    }
    return result;
}

QDateTime DirectoryModel::arrival(const Entry &entry) const
{
    static const QString downloads = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (!m_folder.isLocalFile() || QDir::cleanPath(m_folder.toLocalFile()) != downloads)
        return entry.modified;
    const QDateTime born = QFileInfo(entry.url.toLocalFile()).birthTime();
    return born.isValid() && born > entry.modified ? born : entry.modified;
}

QVariantList DirectoryModel::shelf(const QVariantMap &columns, bool byTime, const QList<QUrl> &often) const
{
    // Au-delà, une seule ligne de dossiers coûterait trop à dessiner
    constexpr int FlowingFolders = 60;
    // Un petit dossier se voit d'un coup d'œil : rien à y remonter
    constexpr int SmallFolder = 8;
    constexpr int MostOften = 6;

    QVariantList lines;
    // Des choses qui vont ensemble : par nature, sous un même titre s'il y en a un
    const auto append = [&](const QString &title, const QList<const Entry *> &entries) {
        QHash<QString, QVariantList> bands;
        for (const Entry *entry : entries)
            bands[PlaceWords::band(entry->name, entry->directory)].append(entry->url);
        const qsizetype start = lines.size();
        for (const QString &band : { QStringLiteral("folders"), QStringLiteral("pictures"),
                                     QStringLiteral("documents"), QStringLiteral("rest") }) {
            const QVariantList urls = bands.value(band);
            const bool flowing = band == u"folders" && urls.size() <= FlowingFolders;
            const qsizetype step = flowing ? FlowingFolders
                : std::max(1, columns.value(band == u"folders" ? QStringLiteral("rest") : band, 1).toInt());
            for (qsizetype from = 0; from < urls.size(); from += step) {
                const bool last = from + step >= urls.size();
                lines.append(QVariantMap { { QStringLiteral("band"), band }, { QStringLiteral("flowing"), flowing },
                                           { QStringLiteral("title"), title },
                                           { QStringLiteral("first"), title.isEmpty() ? from == 0 : lines.size() == start },
                                           { QStringLiteral("last"), title.isEmpty() && last },
                                           { QStringLiteral("urls"), urls.sliced(from, std::min(step, urls.size() - from)) } });
            }
        }
        if (!title.isEmpty() && lines.size() > start) {
            QVariantMap end = lines.last().toMap();
            end.insert(QStringLiteral("last"), true);
            lines.last() = end;
        }
    };

    if (!byTime) {
        QList<const Entry *> all;
        for (const Entry &entry : m_entries)
            all.append(&entry);
        append({}, all);
        return lines;
    }

    QSet<int> raised;
    QList<const Entry *> group;
    if (m_entries.size() > SmallFolder) {
        for (const QUrl &url : often) {
            const int row = rowForUrl(url);
            if (row < 0 || raised.contains(row))
                continue;
            raised.insert(row);
            group.append(&m_entries.at(row));
            if (group.size() == MostOften)
                break;
        }
    }
    append(tr("souvent"), group);

    QList<std::pair<QDateTime, const Entry *>> rest;
    for (int row = 0; row < m_entries.size(); ++row) {
        if (!raised.contains(row))
            rest.append({ arrival(m_entries.at(row)), &m_entries.at(row) });
    }
    // À la même heure, l'ordre du dossier
    std::stable_sort(rest.begin(), rest.end(), [](const auto &a, const auto &b) { return a.first > b.first; });

    const QDateTime now = QDateTime::currentDateTime();
    QString title;
    group.clear();
    for (const auto &[time, entry] : std::as_const(rest)) {
        const QString moment = PlaceWords::moment(time, now);
        if (moment != title) {
            append(title, group);
            group.clear();
            title = moment;
        }
        group.append(entry);
    }
    append(title, group);
    return lines;
}

QVariantMap DirectoryModel::entryAt(int row) const
{
    if (row < 0 || row >= m_entries.size())
        return {};
    const Entry &entry = m_entries.at(row);
    return { { QStringLiteral("url"), entry.url }, { QStringLiteral("name"), entry.name },
             { QStringLiteral("isDirectory"), entry.directory }, { QStringLiteral("bytes"), entry.bytes },
             { QStringLiteral("modified"), entry.modified } };
}

QImage DirectoryModel::previewAt(int row) const
{
    return data(index(row, 0), FilePreview).value<QImage>();
}

QUrl DirectoryModel::urlAt(int row) const
{
    return data(index(row, 0), FileUrl).toUrl();
}

QString DirectoryModel::nameAt(int row) const
{
    return data(index(row, 0), FileName).toString();
}

QVariant DirectoryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case FileName:
        return entry.name;
    case FileUrl:
        return entry.url;
    case IsDirectory:
        return entry.directory;
    case IconName:
        if (!entry.icon.isEmpty())
            return entry.icon;
        if (entry.directory)
            return folderIcon(entry.url.toLocalFile());
        return QMimeDatabase().mimeTypeForFile(entry.name, QMimeDatabase::MatchExtension).iconName();
    case SizeLabel:
        if (entry.bytes == 1)
            return tr("1 octet");
        return entry.bytes < 0 ? QString() : displayLocale.formattedDataSize(entry.bytes);
    case DateLabel:
        return entry.modified.isValid() ? displayLocale.toString(entry.modified, QLocale::ShortFormat) : QString();
    case ModifiedTime:
        return entry.modified;
    case ByteCount:
        return entry.bytes;
    case FilePreview: {
        const auto *preview = m_previews.object(entry.url);
        return preview && preview->matches(entry) ? preview->image : QImage();
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> DirectoryModel::roleNames() const
{
    return {
        { FileName, "fileName" },
        { FileUrl, "fileUrl" },
        { IsDirectory, "isDirectory" },
        { IconName, "iconName" },
        { SizeLabel, "sizeLabel" },
        { DateLabel, "dateLabel" },
        { FilePreview, "filePreview" },
        { ModifiedTime, "modified" },
        { ByteCount, "bytes" },
    };
}
