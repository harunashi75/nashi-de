#include "downloads.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QQuickItem>
#include <QQuickWindow>
#include <QUrl>
#include <QtWebEngineQuick/QQuickWebEngineDownloadRequest>

using namespace Qt::StringLiterals;

namespace {

const QString Service = u"org.freedesktop.Notifications"_s;
const QString Path = u"/org/freedesktop/Notifications"_s;

// La page n'a jamais rien montré : ouverte seulement pour ce téléchargement
// (lien « nouvelle fenêtre » vers un fichier). Elle resterait vide
void closeEmptyPage(QQuickWebEngineDownloadRequest *download)
{
    auto *view = qobject_cast<QQuickItem *>(download->property("view").value<QObject *>());
    if (!view || !view->window())
        return;
    const QUrl url = view->property("url").toUrl();
    if (view->property("canGoBack").toBool())
        return;
    if (url.isEmpty() || url.toString() == "about:blank"_L1 || url == download->url())
        view->window()->close();
}

}

Downloads::Downloads(const QString &directory, QObject *parent)
    : QObject(parent)
    , m_directory(directory)
{
    QDBusConnection::sessionBus().connect(Service, Path, Service, u"ActionInvoked"_s, this,
        SLOT(actionInvoked(uint, QString)));
}

void Downloads::add(QQuickWebEngineDownloadRequest *download)
{
    download->setDownloadDirectory(m_directory);
    download->accept();
    const int key = m_next++;
    m_entries.insert(key, {});
    ++m_active;
    emit activeChanged();

    connect(download, &QWebEngineDownloadRequest::isFinishedChanged, this, [this, key, download] {
        if (download->isFinished())
            finish(key, download);
    });
    connect(download, &QObject::destroyed, this, [this, key] {
        // Détruit avant la fin (profil fermé) : il ne compte plus
        if (m_entries.contains(key) && !m_entries.value(key).finished) {
            m_entries[key].finished = true;
            if (!m_entries.value(key).waiting)
                done(key);
            --m_active;
            emit activeChanged();
        }
    });
    send(key, { tr("Téléchargement en cours"), download->downloadFileName(), {} });
    closeEmptyPage(download);
}

void Downloads::finish(int key, QQuickWebEngineDownloadRequest *download)
{
    if (!m_entries.contains(key) || m_entries.value(key).finished)
        return;
    Entry &entry = m_entries[key];
    entry.finished = true;
    entry.path = QDir(download->downloadDirectory()).filePath(download->downloadFileName());
    switch (download->state()) {
    case QWebEngineDownloadRequest::DownloadCompleted:
        send(key, { tr("Téléchargement terminé"), download->downloadFileName(),
                    { u"default"_s, tr("Ouvrir"), u"folder"_s, tr("Afficher dans le dossier") } });
        break;
    case QWebEngineDownloadRequest::DownloadInterrupted:
        send(key, { tr("Téléchargement échoué"),
                    u"%1\n%2"_s.arg(download->downloadFileName(), download->interruptReasonString()), {} });
        break;
    default:
        // Annulé : la notification de départ n'a plus lieu d'être
        send(key, { {}, {}, {}, true });
        break;
    }
    --m_active;
    emit activeChanged();
}

void Downloads::send(int key, const Message &message)
{
    Entry &entry = m_entries[key];
    if (entry.waiting) {
        entry.queued = message;
        return;
    }
    QDBusMessage call;
    if (message.close) {
        if (entry.notification == 0) {
            done(key);
            return;
        }
        call = QDBusMessage::createMethodCall(Service, Path, Service, u"CloseNotification"_s);
        call << entry.notification;
    } else {
        call = QDBusMessage::createMethodCall(Service, Path, Service, u"Notify"_s);
        call << u"Nashi Web"_s << entry.notification << u"org.nashi.Web"_s << message.title
             << message.body.toHtmlEscaped() << message.actions
             << QVariantMap { { u"desktop-entry"_s, u"org.nashi.Web"_s } } << -1;
    }
    entry.waiting = true;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
        [this, watcher, key, clickable = !message.actions.isEmpty(), close = message.close] {
            watcher->deleteLater();
            Entry &entry = m_entries[key];
            entry.waiting = false;
            if (!close) {
                const QDBusPendingReply<uint> reply = *watcher;
                if (!reply.isError()) {
                    entry.notification = reply.value();
                    if (clickable)
                        m_finished.insert(reply.value(), entry.path);
                }
            }
            if (entry.queued) {
                const Message next = *entry.queued;
                entry.queued.reset();
                send(key, next);
            } else if (entry.finished) {
                done(key);
            }
        });
}

void Downloads::done(int key)
{
    m_entries.remove(key);
}

void Downloads::actionInvoked(uint id, const QString &key)
{
    const QString file = m_finished.value(id);
    if (file.isEmpty())
        return;
    if (key == "folder"_L1)
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(file).absolutePath()));
    else if (key == "default"_L1)
        QDesktopServices::openUrl(QUrl::fromLocalFile(file));
}
