#include "locksystem.h"

#include "services/activityfile.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

using namespace Qt::StringLiterals;

namespace {

QDBusMessage logind(const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s,
        u"org.freedesktop.login1.Manager"_s, method);
}

QDBusMessage networkManager(const QString &path, const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.freedesktop.NetworkManager"_s, path,
        u"org.freedesktop.DBus.Properties"_s, method);
}

const QString NmPath = u"/org/freedesktop/NetworkManager"_s;
const QString NmName = u"org.freedesktop.NetworkManager"_s;

// Appel sans bloquer l'écran : `done` reçoit la réponse
template<typename Done>
void call(QObject *context, const QDBusConnection &bus, const QDBusMessage &message, Done done)
{
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [watcher, done] {
        done(watcher->reply());
        watcher->deleteLater();
    });
}

}

LockSystem::LockSystem(QObject *parent)
    : QObject(parent)
{
    ask(u"CanSuspend"_s, &LockSystem::m_canSuspend);
    ask(u"CanReboot"_s, &LockSystem::m_canReboot);
    ask(u"CanPowerOff"_s, &LockSystem::m_canPowerOff);
    refreshWifi();
}

void LockSystem::ask(const QString &method, bool LockSystem::*answer)
{
    call(this, m_bus, logind(method), [this, answer](const QDBusMessage &reply) {
        // « challenge » demanderait un mot de passe d'administrateur,
        // impossible à saisir ici
        this->*answer = reply.type() == QDBusMessage::ReplyMessage
            && reply.arguments().value(0).toString() == u"yes"_s;
        emit powerChanged();
    });
}

void LockSystem::act(const QString &method)
{
    QDBusMessage message = logind(method);
    message << false; // sans demande interactive d'autorisation
    m_bus.asyncCall(message);
}

void LockSystem::suspend() { act(u"Suspend"_s); }
void LockSystem::reboot() { act(u"Reboot"_s); }
void LockSystem::powerOff() { act(u"PowerOff"_s); }

void LockSystem::refreshWifi()
{
    // Types de périphériques : 2 = Wi-Fi
    QDBusMessage devices = QDBusMessage::createMethodCall(NmName, NmPath, NmName, u"GetDevices"_s);
    call(this, m_bus, devices, [this](const QDBusMessage &reply) {
        if (reply.type() != QDBusMessage::ReplyMessage)
            return;
        const auto paths = qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().value(0));
        for (const QDBusObjectPath &path : paths) {
            QDBusMessage type = networkManager(path.path(), u"Get"_s);
            type << u"org.freedesktop.NetworkManager.Device"_s << u"DeviceType"_s;
            call(this, m_bus, type, [this](const QDBusMessage &answer) {
                if (answer.arguments().value(0).value<QDBusVariant>().variant().toUInt() == 2) {
                    m_wifiAvailable = true;
                    emit wifiChanged();
                }
            });
        }
    });

    QDBusMessage state = networkManager(NmPath, u"Get"_s);
    state << NmName << u"WirelessEnabled"_s;
    call(this, m_bus, state, [this](const QDBusMessage &reply) {
        if (reply.type() != QDBusMessage::ReplyMessage)
            return;
        m_wifiEnabled = reply.arguments().value(0).value<QDBusVariant>().variant().toBool();
        emit wifiChanged();
    });
}

QVariantMap LockSystem::activitySince(double sinceMs) const
{
    return Nashi::Activity::summary(Nashi::Activity::read(Nashi::Activity::defaultPath()), qint64(sinceMs));
}

void LockSystem::setWifiEnabled(bool enabled)
{
    QDBusMessage message = networkManager(NmPath, u"Set"_s);
    message << NmName << u"WirelessEnabled"_s << QVariant::fromValue(QDBusVariant(enabled));
    call(this, m_bus, message, [this](const QDBusMessage &) { refreshWifi(); });
}
