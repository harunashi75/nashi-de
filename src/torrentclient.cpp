#include "torrentclient.h"

#include <QDBusPendingCallWatcher>
#include <QJsonArray>
#include <QJsonDocument>

using namespace Qt::StringLiterals;

namespace {
const QString Service = u"org.nashi.Torrent"_s;
const QString Path = u"/Torrent"_s;
}

TorrentClient::TorrentClient(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus), m_watcher(Service, bus, QDBusServiceWatcher::WatchForOwnerChange)
{
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
        [this](const QString &, const QString &, const QString &owner) {
            if (!owner.isEmpty())
                return refresh();
            m_transfers.reset();
            emit changed();
        });
    m_bus.connect(QString(), Path, Service, u"Changed"_s, this, SLOT(refresh()));
    // Torrent déjà ouvert quand le bureau arrive
    refresh();
}

QDBusMessage TorrentClient::method(const QString &name) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, Service, name);
    message.setAutoStartService(false);
    return message;
}

void TorrentClient::refresh()
{
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(method(u"Transfers"_s), 2000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusMessage reply = watcher->reply();
        std::optional<QVariantList> transfers;
        if (reply.type() == QDBusMessage::ReplyMessage)
            transfers = QJsonDocument::fromJson(reply.arguments().value(0).toString().toUtf8())
                            .array().toVariantList();
        if (transfers == m_transfers)
            return;
        m_transfers = transfers;
        emit changed();
    });
}

void TorrentClient::pause(bool paused)
{
    m_bus.asyncCall(method(paused ? u"PauseAll"_s : u"ResumeAll"_s), 2000);
}
