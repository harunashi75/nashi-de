#include "fileactions.h"

#include <KIO/CopyJob>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>

#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QStandardPaths>

namespace {
const auto CutSelection = QStringLiteral("application/x-kde-cutselection");
}

FileActions::FileActions(QObject *parent)
    : QObject(parent)
{
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        ++m_clipboardRevision;
        emit clipboardChanged();
    });
}

QUrl FileActions::home() const
{
    return QUrl::fromLocalFile(QDir::homePath());
}

QVariantList FileActions::places() const
{
    QVariantList places;
    QStringList seen;
    auto add = [&](const QString &name, const QString &icon, const QString &path) {
        if (!QFileInfo(path).isDir() || seen.contains(path))
            return;
        seen.append(path);
        places.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("icon"), icon },
            { QStringLiteral("url"), QUrl::fromLocalFile(path) },
        });
    };
    add(tr("Dossier personnel"), QStringLiteral("user-home-symbolic"), QDir::homePath());
    add(tr("Bureau"), QStringLiteral("user-desktop-symbolic"), QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
    add(tr("Documents"), QStringLiteral("folder-documents-symbolic"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    add(tr("Téléchargements"), QStringLiteral("folder-download-symbolic"), QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    add(tr("Images"), QStringLiteral("folder-pictures-symbolic"), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
    add(tr("Musique"), QStringLiteral("folder-music-symbolic"), QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
    add(tr("Vidéos"), QStringLiteral("folder-videos-symbolic"), QStandardPaths::writableLocation(QStandardPaths::MoviesLocation));
    add(tr("Système de fichiers"), QStringLiteral("drive-harddisk-symbolic"), QDir::rootPath());
    return places;
}

bool FileActions::canPaste() const
{
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    return mime && mime->hasUrls();
}

bool FileActions::busy() const { return m_busy; }

void FileActions::openFile(const QUrl &url)
{
    if (!url.isLocalFile())
        return;
    auto *job = new KIO::OpenUrlJob(url);
    job->setRunExecutables(false);
    connect(job, &KJob::result, this, [this](KJob *completed) {
        if (completed->error())
            emit failed(completed->errorString());
    });
    job->start();
}

void FileActions::openTerminal(const QUrl &folder)
{
    if (!folder.isLocalFile() || !QFileInfo(folder.toLocalFile()).isDir())
        return;
    const QDir executableDir(QCoreApplication::applicationDirPath());
    QString program = executableDir.filePath(QStringLiteral("nashi-terminal"));
    if (!QFileInfo(program).isExecutable())
        program = executableDir.filePath(QStringLiteral("../terminal/nashi-terminal"));
    if (!QFileInfo(program).isExecutable())
        program = QStringLiteral(NASHI_TERMINAL_BIN);
    if (!QProcess::startDetached(program, { QStringLiteral("--workdir"), folder.toLocalFile() }))
        emit failed(tr("Impossible d’ouvrir Nashi Terminal."));
}

bool FileActions::validName(const QString &name)
{
    return !name.trimmed().isEmpty() && name != QStringLiteral(".") && name != QStringLiteral("..")
        && !name.contains(QLatin1Char('/')) && !name.contains(QChar::Null);
}

void FileActions::createFolder(const QUrl &folder, const QString &name)
{
    if (m_busy || !folder.isLocalFile())
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom de dossier est invalide."));
        return;
    }
    const QUrl destination = QUrl::fromLocalFile(QDir(folder.toLocalFile()).filePath(name));
    track(KIO::mkdir(destination), tr("Dossier créé."));
}

void FileActions::rename(const QUrl &url, const QString &name)
{
    if (m_busy || !url.isLocalFile())
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom est invalide."));
        return;
    }
    const QFileInfo source(url.toLocalFile());
    if (source.fileName() == name)
        return;
    const QUrl destination = QUrl::fromLocalFile(source.dir().filePath(name));
    track(KIO::moveAs(url, destination, KIO::HideProgressInfo), tr("Élément renommé."));
}

void FileActions::trash(const QUrl &url)
{
    if (!m_busy && url.isLocalFile())
        track(KIO::trash(url, KIO::HideProgressInfo), tr("Élément mis à la corbeille."));
}

void FileActions::copyToClipboard(const QUrl &url, bool cut)
{
    if (!url.isLocalFile())
        return;
    auto *mime = new QMimeData;
    mime->setUrls({url});
    mime->setData(CutSelection, cut ? "1" : "0");
    QGuiApplication::clipboard()->setMimeData(mime);
    emit finished(cut ? tr("Élément coupé.") : tr("Élément copié."));
}

void FileActions::paste(const QUrl &folder)
{
    if (m_busy || !folder.isLocalFile() || !canPaste())
        return;

    auto *clipboard = QGuiApplication::clipboard();
    const auto *mime = clipboard->mimeData();
    QList<QUrl> sources;
    for (const QUrl &url : mime->urls()) {
        if (!url.isLocalFile()) {
            emit failed(tr("Seuls les fichiers et dossiers locaux peuvent être collés ici."));
            return;
        }
        if (!sources.contains(url))
            sources.append(url);
    }
    if (sources.isEmpty())
        return;

    const bool cut = mime->data(CutSelection) == "1";
    auto *job = cut ? KIO::move(sources, folder, KIO::HideProgressInfo)
                    : KIO::copy(sources, folder, KIO::HideProgressInfo);

    if (cut) {
        const quint64 requestedRevision = m_clipboardRevision;
        connect(job, &KJob::result, this, [this, clipboard, requestedRevision](KJob *completed) {
            if (!completed->error() && requestedRevision == m_clipboardRevision)
                clipboard->clear();
        });
    }
    track(job, cut ? tr("Éléments déplacés.") : tr("Éléments copiés."));
}

void FileActions::track(KJob *job, const QString &message)
{
    m_busy = true;
    emit busyChanged();
    job->setUiDelegate(nullptr);

    connect(job, &KJob::result, this, [this, message](KJob *completed) {
        m_busy = false;
        emit busyChanged();
        if (completed->error())
            emit failed(completed->errorString());
        else
            emit finished(message);
    });
}
