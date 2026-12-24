#include "appupdates.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace
{
const auto service = u"org.nashi.Store"_s;
const auto path = u"/org/nashi/Store"_s;

QDBusMessage storeCall(const QString &method, const QVariantList &args = {})
{
    auto message = QDBusMessage::createMethodCall(service, path, service, method);
    message.setArguments(args);
    return message;
}

bool missing(const QDBusError &error)
{
    return error.type() == QDBusError::ServiceUnknown || error.type() == QDBusError::UnknownObject
        || error.type() == QDBusError::UnknownMethod;
}
}

AppUpdates::AppUpdates(QObject *parent)
    : QObject(parent)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(service, path, service, u"Started"_s, this, SLOT(storeStarted(QString,QString)));
    bus.connect(service, path, service, u"Done"_s, this, SLOT(storeDone(QString,QString,bool,QString)));
}

QVariantList AppUpdates::rows(const QString &json)
{
    QVariantList result;
    for (const QJsonValue &item : QJsonDocument::fromJson(json.toUtf8()).array()) {
        const QJsonObject row = item.toObject();
        const QString id = row.value("id"_L1).toString();
        if (id.isEmpty())
            continue;
        result.append(QVariantMap{
            {u"id"_s, id},
            {u"name"_s, row.value("name"_L1).toString(id)},
            {u"source"_s, row.value("sourceLabel"_L1).toString()},
            {u"busy"_s, row.value("busy"_L1).toBool()},
        });
    }
    return result;
}

void AppUpdates::check(bool refresh)
{
    if (m_checking)
        return;
    m_checking = true;
    emit changed();
    // Le Store peut devoir démarrer, lire son catalogue et Flathub
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(storeCall(u"Updates"_s, {refresh}), 180000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QString> reply = *call;
        m_checking = false;
        if (reply.isError()) {
            m_available = !missing(reply.error());
            if (m_available)
                emit failed(tr("Le Store n’a pas répondu."));
        } else {
            m_available = true;
            m_checked = true;
            m_apps = rows(reply.value());
        }
        emit changed();
    });
}

void AppUpdates::updateAll()
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(storeCall(u"UpdateAll"_s), 30000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<int> reply = *call;
        if (reply.isError())
            emit failed(tr("Le Store n’a pas répondu."));
        else if (reply.value() == 0)
            check(false);
    });
}

void AppUpdates::openStore()
{
    QDBusConnection::sessionBus().asyncCall(storeCall(u"Show"_s, {u"updates"_s, QString(), QString()}));
}

void AppUpdates::storeStarted(const QString &id, const QString &verb)
{
    if (verb != "update"_L1)
        return;
    m_running.insert(id);
    for (QVariant &item : m_apps) {
        QVariantMap row = item.toMap();
        if (row.value(u"id"_s) == id) {
            row.insert(u"busy"_s, true);
            item = row;
        }
    }
    emit changed();
}

void AppUpdates::storeDone(const QString &id, const QString &verb, bool ok, const QString &message)
{
    if (verb != "update"_L1)
        return;
    m_running.remove(id);
    if (!ok && !message.isEmpty())
        emit failed(message);
    emit changed();
    // La liste, relue quand tout est fini
    if (m_running.isEmpty())
        check(false);
}
