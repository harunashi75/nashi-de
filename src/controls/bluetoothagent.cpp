#include "bluetoothagent.h"

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QRegularExpression>

#include <utility>

namespace {
const auto Bluez = QStringLiteral("org.bluez");
const auto Path = QStringLiteral("/org/nashi/BluetoothAgent");
const auto Agent = QStringLiteral("org.bluez.Agent1");
const auto Rejected = QStringLiteral("org.bluez.Error.Rejected");

QDBusMessage managerCall(const QString &service, const QString &method)
{
    auto message = QDBusMessage::createMethodCall(service, QStringLiteral("/org/bluez"),
        QStringLiteral("org.bluez.AgentManager1"), method);
    message << QVariant::fromValue(QDBusObjectPath(Path));
    return message;
}
}

BluetoothAgent::BluetoothAgent(QObject *parent) : QDBusVirtualObject(parent) {}

BluetoothAgent::~BluetoothAgent()
{
    rejectRequest();
    auto bus = QDBusConnection::systemBus();
    if (!m_owner.isEmpty())
        bus.asyncCall(managerCall(m_owner, QStringLiteral("UnregisterAgent")));
    if (busy())
        bus.unregisterObject(Path);
}

QString BluetoothAgent::introspect(const QString &) const
{
    return QStringLiteral(
        "<interface name='org.bluez.Agent1'>"
        "<method name='Release'/>"
        "<method name='Cancel'/>"
        "<method name='RequestPinCode'><arg type='o' direction='in'/><arg type='s' direction='out'/></method>"
        "<method name='DisplayPinCode'><arg type='o' direction='in'/><arg type='s' direction='in'/></method>"
        "<method name='RequestPasskey'><arg type='o' direction='in'/><arg type='u' direction='out'/></method>"
        "<method name='DisplayPasskey'><arg type='o' direction='in'/><arg type='u' direction='in'/><arg type='q' direction='in'/></method>"
        "<method name='RequestConfirmation'><arg type='o' direction='in'/><arg type='u' direction='in'/></method>"
        "<method name='RequestAuthorization'><arg type='o' direction='in'/></method>"
        "<method name='AuthorizeService'><arg type='o' direction='in'/><arg type='s' direction='in'/></method>"
        "</interface>");
}

void BluetoothAgent::pair(const QString &device, std::function<void(bool, const QString &)> complete)
{
    if (busy())
        return;
    auto bus = QDBusConnection::systemBus();
    if (!bus.registerVirtualObject(Path, this)) {
        complete(false, tr("Impossible d’enregistrer l’agent Bluetooth."));
        return;
    }

    m_device = device;
    m_complete = std::move(complete);
    m_cancelled = false;
    auto lookup = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"), QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetNameOwner"));
    lookup << Bluez;
    auto *owner = new QDBusPendingCallWatcher(bus.asyncCall(lookup), this);
    connect(owner, &QDBusPendingCallWatcher::finished, this, [this, owner] {
        owner->deleteLater();
        if (owner->isError() || m_cancelled) {
            finish(owner->isError() ? owner->error().message() : QString());
            return;
        }
        m_owner = owner->reply().arguments().value(0).toString();
        if (!m_owner.startsWith(QLatin1Char(':'))) {
            finish(tr("Impossible d’identifier le service BlueZ."));
            return;
        }
        registerAgent();
    });
}

void BluetoothAgent::registerAgent()
{
    const auto bus = QDBusConnection::systemBus();
    auto registration = managerCall(m_owner, QStringLiteral("RegisterAgent"));
    registration << QStringLiteral("KeyboardDisplay");
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(registration), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, bus] {
        watcher->deleteLater();
        if (watcher->isError() || m_cancelled) {
            finish(watcher->isError() ? watcher->error().message() : QString());
            return;
        }
        m_pairing = true;
        auto message = QDBusMessage::createMethodCall(m_owner, m_device, QStringLiteral("org.bluez.Device1"), QStringLiteral("Pair"));
        auto *pairing = new QDBusPendingCallWatcher(bus.asyncCall(message, 90000), this);
        connect(pairing, &QDBusPendingCallWatcher::finished, this, [this, pairing] {
            pairing->deleteLater();
            finish(pairing->isError() ? pairing->error().message() : QString());
        });
    });
}

bool BluetoothAgent::handleMessage(const QDBusMessage &message, const QDBusConnection &connection)
{
    if (message.interface() != Agent)
        return false;
    if (!m_pairing || message.service() != m_owner)
        return connection.send(message.createErrorReply(Rejected, tr("Appel non autorisé.")));

    const QString method = message.member();
    if (method == QStringLiteral("Cancel") || method == QStringLiteral("Release")) {
        rejectRequest();
        setPrompt();
        return connection.send(message.createReply());
    }

    const auto args = message.arguments();
    if (m_cancelled || args.value(0).value<QDBusObjectPath>().path() != m_device)
        return connection.send(message.createErrorReply(Rejected, tr("Appareil non sélectionné.")));
    const QString passkey = QStringLiteral("%1").arg(args.value(1).toUInt(), 6, 10, QLatin1Char('0'));
    if (method == QStringLiteral("DisplayPinCode") || method == QStringLiteral("DisplayPasskey")) {
        setPrompt(QStringLiteral("display"), method == QStringLiteral("DisplayPinCode") ? args.value(1).toString() : passkey);
        return connection.send(message.createReply());
    }

    QString type;
    QString code;
    if (method == QStringLiteral("RequestPinCode"))
        type = QStringLiteral("pin");
    else if (method == QStringLiteral("RequestPasskey"))
        type = QStringLiteral("passkey");
    else if (method == QStringLiteral("RequestConfirmation") || method == QStringLiteral("RequestAuthorization")
             || method == QStringLiteral("AuthorizeService")) {
        type = QStringLiteral("confirm");
        if (method == QStringLiteral("RequestConfirmation"))
            code = passkey;
    } else {
        return false;
    }
    rejectRequest();
    message.setDelayedReply(true);
    m_request = message;
    setPrompt(type, code);
    return true;
}

void BluetoothAgent::setPrompt(const QString &type, const QString &code)
{
    m_prompt = type.isEmpty() ? QVariantMap{} : QVariantMap{
        {QStringLiteral("type"), type}, {QStringLiteral("code"), code}};
    emit promptChanged();
}

void BluetoothAgent::answer(const QString &code)
{
    if (m_request.type() == QDBusMessage::InvalidMessage)
        return;
    QDBusMessage reply = m_request.createReply();
    const auto type = m_prompt.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("passkey")) {
        static const QRegularExpression digits(QStringLiteral("^[0-9]{1,6}$"));
        if (!digits.match(code).hasMatch())
            return;
        reply << code.toUInt();
    } else if (type == QStringLiteral("pin")) {
        static const QRegularExpression pin(QStringLiteral("^[ -~]{1,16}$"));
        if (!pin.match(code).hasMatch())
            return;
        reply << code;
    }
    m_request = {};
    QDBusConnection::systemBus().send(reply);
    setPrompt();
}

void BluetoothAgent::rejectRequest()
{
    if (m_request.type() != QDBusMessage::InvalidMessage) {
        QDBusConnection::systemBus().send(m_request.createErrorReply(Rejected, tr("Appairage annulé.")));
        m_request = {};
    }
}

void BluetoothAgent::cancel()
{
    if (!busy() || m_cancelled)
        return;
    m_cancelled = true;
    rejectRequest();
    setPrompt();
    if (m_pairing) {
        QDBusConnection::systemBus().asyncCall(QDBusMessage::createMethodCall(
            m_owner, m_device, QStringLiteral("org.bluez.Device1"), QStringLiteral("CancelPairing")));
    }
}

void BluetoothAgent::finish(const QString &error)
{
    rejectRequest();
    auto bus = QDBusConnection::systemBus();
    if (m_owner.startsWith(QLatin1Char(':')))
        bus.asyncCall(managerCall(m_owner, QStringLiteral("UnregisterAgent")));
    bus.unregisterObject(Path);
    m_owner.clear();
    m_device.clear();
    m_pairing = false;
    setPrompt();
    auto complete = std::exchange(m_complete, {});
    complete(!m_cancelled && error.isEmpty(), m_cancelled ? QString() : error);
}
