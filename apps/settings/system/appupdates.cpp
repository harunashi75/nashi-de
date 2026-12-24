#include "appupdates.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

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
}

void AppUpdates::check(bool refresh)
{
    if (m_checking)
        return;
    m_checking = true;
    emit changed();
    const auto finish = [this](const QDBusError &error) {
        m_checking = false;
        if (error.isValid()) {
            m_available = !missing(error);
            if (m_available)
                emit failed(tr("Le Store n’a pas répondu."));
        }
        emit changed();
    };
    // Updates répond une fois la vérification finie ; ensuite, le compte. Le
    // Store peut devoir démarrer, lire son catalogue et interroger Flathub
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(storeCall(u"Updates"_s, {refresh}), 180000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, finish](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (call->isError())
            return finish(call->error());
        auto *counting = new QDBusPendingCallWatcher(
            QDBusConnection::sessionBus().asyncCall(storeCall(u"UpdateCount"_s), 5000), this);
        connect(counting, &QDBusPendingCallWatcher::finished, this, [this, finish](QDBusPendingCallWatcher *answer) {
            answer->deleteLater();
            const QDBusPendingReply<int> reply = *answer;
            if (!reply.isError()) {
                m_available = true;
                m_checked = true;
                m_count = reply.value();
            }
            finish(reply.error());
        });
    });
}

void AppUpdates::openStore()
{
    QDBusConnection::sessionBus().asyncCall(storeCall(u"Show"_s, {u"updates"_s, QString(), QString()}));
}
