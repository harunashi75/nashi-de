#include "directorymodel.h"

#include <QDir>
#include <QMimeDatabase>

namespace {
enum Role { FileName = Qt::UserRole + 1, FileUrl, IsDirectory, IconName };

QString searchKey(const QString &text)
{
    QString key;
    for (const QChar character : text.normalized(QString::NormalizationForm_D).toCaseFolded()) {
        if (character.category() != QChar::Mark_NonSpacing)
            key += character;
    }
    return key;
}
}

DirectoryModel::DirectoryModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_files.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_files.sort(0);
    m_refresh.setSingleShot(true);
    connect(&m_refresh, &QTimer::timeout, this, &DirectoryModel::refresh);

    // QFileSystemModel parcourt le disque sur un thread de travail. On
    // projette uniquement les enfants du dossier de cette vue sur la grille.
    const auto scheduleRefresh = [this] { m_refresh.start(); };
    connect(&m_files, &QFileSystemModel::directoryLoaded, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::rowsInserted, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::rowsRemoved, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::layoutChanged, this, scheduleRefresh);
    connect(&m_files, &QAbstractItemModel::dataChanged, this, scheduleRefresh);
}

QUrl DirectoryModel::folder() const { return QUrl::fromLocalFile(m_path); }
QString DirectoryModel::path() const { return m_path; }
QString DirectoryModel::title() const { return m_path == QDir::rootPath() ? m_path : QFileInfo(m_path).fileName(); }
bool DirectoryModel::canGoBack() const { return m_position > 0; }
bool DirectoryModel::canGoForward() const { return m_position + 1 < m_history.size(); }
bool DirectoryModel::canGoUp() const { return !m_path.isEmpty() && m_path != QDir::rootPath(); }
QString DirectoryModel::search() const { return m_search; }
bool DirectoryModel::showHidden() const { return m_files.filter().testFlag(QDir::Hidden); }

void DirectoryModel::setSearch(const QString &text)
{
    if (text == m_search)
        return;
    m_search = text;
    m_searchKey = searchKey(text.trimmed());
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
    emit showHiddenChanged();
}

bool DirectoryModel::readableDirectory(const QString &path)
{
    const QFileInfo info(path);
    return info.isDir() && info.isReadable() && info.isExecutable();
}

bool DirectoryModel::openFolder(const QUrl &url)
{
    if (!url.isLocalFile())
        return false;
    const QString destination = QDir::cleanPath(url.toLocalFile());
    if (!readableDirectory(destination)) {
        emit failed(tr("Impossible d’ouvrir le dossier « %1 ».").arg(destination));
        return false;
    }
    if (destination == m_path)
        return true;

    m_history.resize(m_position + 1);
    m_history.append(destination);
    m_position = m_history.size() - 1;
    applyLocation(destination);
    return true;
}

bool DirectoryModel::openPath(const QString &text)
{
    if (text.startsWith(QStringLiteral("file://")))
        return openFolder(QUrl(text));

    QString destination = text;
    if (destination == QStringLiteral("~") || destination.startsWith(QStringLiteral("~/")))
        destination.replace(0, 1, QDir::homePath());
    if (QDir::isRelativePath(destination))
        destination = QDir(m_path).absoluteFilePath(destination);
    return openFolder(QUrl::fromLocalFile(destination));
}

void DirectoryModel::goBack() { goToHistory(m_position - 1); }
void DirectoryModel::goForward() { goToHistory(m_position + 1); }

void DirectoryModel::goUp()
{
    if (canGoUp())
        openPath(QStringLiteral(".."));
}

void DirectoryModel::reload()
{
    if (!m_path.isEmpty()) {
        m_files.setRootPath(QString());
        m_files.setRootPath(m_path);
        refresh();
    }
}

void DirectoryModel::goToHistory(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    const QString destination = m_history.at(index);
    if (!readableDirectory(destination)) {
        emit failed(tr("Le dossier « %1 » n’est plus accessible.").arg(destination));
        m_history.removeAt(index);
        if (index < m_position)
            --m_position;
        emit locationChanged();
        return;
    }
    m_position = index;
    applyLocation(destination);
}

void DirectoryModel::applyLocation(const QString &path)
{
    m_path = path;
    m_files.setRootPath(path);
    if (m_search.isEmpty())
        refresh();
    else
        setSearch(QString());
    emit locationChanged();
}

void DirectoryModel::refresh()
{
    QFileInfoList entries;
    const QModelIndex root = m_files.index(m_path);
    if (!m_path.isEmpty() && root.isValid()) {
        const int rows = m_files.rowCount(root);
        entries.reserve(rows);
        for (int row = 0; row < rows; ++row) {
            const QFileInfo info = m_files.fileInfo(m_files.index(row, 0, root));
            if (m_searchKey.isEmpty() || searchKey(info.fileName()).contains(m_searchKey))
                entries.append(info);
        }
    }

    if (entries == m_entries)
        return;
    beginResetModel();
    m_entries = std::move(entries);
    endResetModel();
}

int DirectoryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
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
    const QFileInfo &info = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case FileName:
        return info.fileName();
    case FileUrl:
        return QUrl::fromLocalFile(info.absoluteFilePath());
    case IsDirectory:
        return info.isDir();
    case IconName:
        if (info.isDir())
            return QStringLiteral("folder");
        return QMimeDatabase().mimeTypeForFile(info.fileName(), QMimeDatabase::MatchExtension).iconName();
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
    };
}
