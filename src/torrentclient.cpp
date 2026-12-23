#include "torrentclient.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QJsonArray>
#include <QJsonDocument>

using namespace Qt::StringLiterals;

namespace TorrentClient
{

static QDBusMessage call(const QString &method)
{
    QDBusMessage message = QDBusMessage::createMethodCall(u"org.nashi.Torrent"_s, u"/Torrent"_s,
        u"org.nashi.Torrent"_s, method);
    message.setAutoStartService(false);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 300);
}

std::optional<QVariantList> transfers()
{
    const QDBusMessage reply = call(u"Transfers"_s);
    if (reply.type() != QDBusMessage::ReplyMessage)
        return std::nullopt;
    return QJsonDocument::fromJson(reply.arguments().value(0).toString().toUtf8()).array().toVariantList();
}

void pause(bool paused)
{
    call(paused ? u"PauseAll"_s : u"ResumeAll"_s);
}

}
