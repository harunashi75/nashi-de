#include "storeclient.h"

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace {

const auto service = u"org.nashi.Store"_s;
const auto path = u"/org/nashi/Store"_s;

// Le Store démarre et lit son catalogue avant de répondre
constexpr int Catalog = 30000;
// Il répond pour l'AUR en 6 s au plus, même sans réseau
constexpr int Aur = 8000;
constexpr int Action = 5000;
// Vérifier les mises à jour passe par le réseau
constexpr int Updates = 180000;

QDBusMessage method(const QString &name, const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, service, name);
    message.setArguments(arguments);
    return message;
}

QJsonDocument json(const QDBusMessage &reply)
{
    return QJsonDocument::fromJson(reply.arguments().value(0).toString().toUtf8());
}

std::optional<QVariantList> rows(const QDBusMessage &reply)
{
    if (reply.type() != QDBusMessage::ReplyMessage)
        return std::nullopt;
    return json(reply).array().toVariantList();
}

bool accepted(const QDBusMessage &reply)
{
    return reply.type() == QDBusMessage::ReplyMessage && reply.arguments().value(0).toBool();
}

}

StoreClient::StoreClient(QObject *parent)
    : QObject(parent)
{
}

void StoreClient::call(const QString &name, const QVariantList &arguments, int timeout,
                       const std::function<void(const QDBusMessage &)> &done, bool start)
{
    QDBusMessage message = method(name, arguments);
    message.setAutoStartService(start);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, timeout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [done](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        done(call->reply());
    });
}

void StoreClient::checkUpdates(const std::function<void(bool ok)> &done)
{
    call(u"CheckUpdates"_s, {}, Updates, [done](const QDBusMessage &reply) {
        done(reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().value(0).toString().isEmpty());
    });
}

void StoreClient::showUpdates()
{
    QDBusConnection::sessionBus().asyncCall(method(u"Show"_s, { u"updates"_s, QString(), QString() }));
}

StoreCapabilities::Sources StoreClient::sources()
{
    return {
        .find = [this](const QString &query, int limit, const auto &then) {
            call(u"Find"_s, { query, limit }, Catalog, [then](const QDBusMessage &reply) { then(rows(reply)); });
        },
        .findAur = [this](const QString &query, int limit, const auto &then) {
            call(u"FindAur"_s, { query, limit }, Aur, [then](const QDBusMessage &reply) { then(rows(reply)); });
        },
        .details = [this](const QString &id, const auto &then) {
            call(u"Details"_s, { id }, Action, [then](const QDBusMessage &reply) {
                then(json(reply).object().toVariantMap());
            });
        },
        .install = [this](const QString &id, const auto &then) {
            call(u"Install"_s, { id, QString() }, Action, [then](const QDBusMessage &reply) { then(accepted(reply)); });
        },
        .remove = [this](const QString &id, const auto &then) {
            call(u"Remove"_s, { id }, Action, [then](const QDBusMessage &reply) { then(accepted(reply)); });
        },
        .update = [this](const QString &id, const auto &then) {
            call(u"Update"_s, { id }, Action, [then](const QDBusMessage &reply) { then(accepted(reply)); });
        },
        .cancel = [](const QString &id) {
            QDBusMessage message = method(u"Cancel"_s, { id });
            message.setAutoStartService(false);
            QDBusConnection::sessionBus().asyncCall(message);
        },
        .updateAll = [this](const auto &then) {
            call(u"UpdateAll"_s, {}, Catalog, [then](const QDBusMessage &reply) {
                then(reply.type() == QDBusMessage::ReplyMessage ? std::optional(reply.arguments().value(0).toInt())
                                                               : std::nullopt);
            });
        },
        .sets = [this](const auto &then) {
            call(u"Sets"_s, {}, Catalog, [then](const QDBusMessage &reply) { then(rows(reply)); });
        },
        .installSet = [this](const QString &set, const auto &then) {
            call(u"InstallSet"_s, { set }, Action, [then](const QDBusMessage &reply) {
                then(reply.arguments().value(0).toInt());
            });
        },
        .systemUpdates = [this](const auto &then) {
            call(u"SystemUpdates"_s, {}, Action, [then](const QDBusMessage &reply) {
                then(reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).toInt() : -1);
            }, false);
        },
        .updateSystem = [this](bool everything, const auto &then) {
            call(everything ? u"UpdateEverything"_s : u"UpdateSystem"_s, {}, Updates, [then](const QDBusMessage &reply) {
                then(reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).toString() : QString());
            });
        },
        .show = [](const QString &page, const QString &id, const QString &query) {
            QDBusConnection::sessionBus().asyncCall(method(u"Show"_s, { page, id, query }));
        },
    };
}
