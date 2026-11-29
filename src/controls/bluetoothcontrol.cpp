#include "bluetoothcontrol.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDebug>

using namespace BluezLogic;

namespace
{
constexpr auto BluezService = "org.bluez";
constexpr auto ObjectManagerInterface = "org.freedesktop.DBus.ObjectManager";
constexpr auto PropertiesInterface = "org.freedesktop.DBus.Properties";

// La connexion à un appareil peut prendre du temps (appairage audio…)
constexpr int DeviceCallTimeoutMs = 30000;

// a{sa{sv}} : interfaces d'un objet et leurs propriétés
Interfaces readInterfaces(const QVariant &value)
{
    Interfaces interfaces;

    if (value.userType() == qMetaTypeId<QDBusArgument>())
        value.value<QDBusArgument>() >> interfaces;

    return interfaces;
}

void callAsync(
    QObject *context,
    const QDBusMessage &message,
    const QString &what,
    int timeout = -1
)
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(message, timeout),
        context
    );

    QObject::connect(
        watcher,
        &QDBusPendingCallWatcher::finished,
        context,
        [watcher, what]()
        {
            watcher->deleteLater();

            if (watcher->isError()) {
                qWarning()
                    << "Nashi BluetoothControl:"
                    << what
                    << watcher->error().message();
            }
        }
    );
}
}

BluetoothControl::BluetoothControl(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::systemBus();

    if (!bus.isConnected()) {
        qWarning()
            << "Nashi BluetoothControl:"
            << "bus système D-Bus indisponible";
        return;
    }

    const QString service = QString::fromLatin1(BluezService);

    bus.connect(
        service,
        QStringLiteral("/"),
        QString::fromLatin1(ObjectManagerInterface),
        QStringLiteral("InterfacesAdded"),
        this,
        SLOT(onInterfacesAdded(QDBusMessage))
    );

    bus.connect(
        service,
        QStringLiteral("/"),
        QString::fromLatin1(ObjectManagerInterface),
        QStringLiteral("InterfacesRemoved"),
        this,
        SLOT(onInterfacesRemoved(QDBusMessage))
    );

    // Chemin vide : tous les objets de BlueZ
    bus.connect(
        service,
        QString(),
        QString::fromLatin1(PropertiesInterface),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onPropertiesChanged(QDBusMessage))
    );

    // bluetoothd démarré, arrêté ou redémarré
    m_serviceWatcher = new QDBusServiceWatcher(
        service,
        bus,
        QDBusServiceWatcher::WatchForOwnerChange,
        this
    );

    connect(
        m_serviceWatcher,
        &QDBusServiceWatcher::serviceOwnerChanged,
        this,
        [this](const QString &, const QString &, const QString &newOwner)
        {
            m_objects.clear();
            publish();

            if (!newOwner.isEmpty())
                loadObjects();
        }
    );

    loadObjects();
}

bool BluetoothControl::bluetoothAvailable() const
{
    return m_bluetoothAvailable;
}

bool BluetoothControl::bluetoothEnabled() const
{
    return m_bluetoothEnabled;
}

QString BluetoothControl::bluetoothControllerName() const
{
    return m_bluetoothControllerName;
}

QVariantList BluetoothControl::bluetoothDevices() const
{
    return m_bluetoothDevices;
}

// ============================================================
// Copie locale des objets BlueZ
// ============================================================

void BluetoothControl::loadObjects()
{
    const QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(BluezService),
        QStringLiteral("/"),
        QString::fromLatin1(ObjectManagerInterface),
        QStringLiteral("GetManagedObjects")
    );

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(message),
        this
    );

    connect(
        watcher,
        &QDBusPendingCallWatcher::finished,
        this,
        [this, watcher]()
        {
            watcher->deleteLater();

            m_objects.clear();

            // Erreur : BlueZ absent, donc pas de Bluetooth
            if (!watcher->isError()) {
                const QDBusMessage reply = watcher->reply();

                // a{oa{sa{sv}}}
                const QDBusArgument arg =
                    reply.arguments().value(0).value<QDBusArgument>();

                arg.beginMap();

                while (!arg.atEnd()) {
                    QDBusObjectPath path;
                    Interfaces interfaces;

                    arg.beginMapEntry();
                    arg >> path >> interfaces;
                    arg.endMapEntry();

                    mergeInterfaces(m_objects, path.path(), interfaces);
                }

                arg.endMap();
            }

            publish();
        }
    );
}

void BluetoothControl::onInterfacesAdded(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();

    if (args.size() < 2)
        return;

    mergeInterfaces(
        m_objects,
        args.at(0).value<QDBusObjectPath>().path(),
        readInterfaces(args.at(1))
    );

    publish();
}

void BluetoothControl::onInterfacesRemoved(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();

    if (args.size() < 2)
        return;

    const bool changed = removeInterfaces(
        m_objects,
        args.at(0).value<QDBusObjectPath>().path(),
        args.at(1).toStringList()
    );

    if (changed)
        publish();
}

void BluetoothControl::onPropertiesChanged(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();

    if (args.size() < 3)
        return;

    const bool known = applyPropertiesChanged(
        m_objects,
        message.path(),
        args.at(0).toString(),
        qdbus_cast<QVariantMap>(args.at(1)),
        args.at(2).toStringList()
    );

    if (known)
        publish();
}

// ============================================================
// Publication de l'état
// ============================================================

void BluetoothControl::publish()
{
    const QString adapter = adapterPath(m_objects);

    const QVariantMap props =
        m_objects.value(adapter).value(AdapterInterface);

    const bool available = !adapter.isEmpty();
    const bool enabled = props.value(QStringLiteral("Powered")).toBool();
    const QString controllerName =
        props.value(QStringLiteral("Alias")).toString();
    const QVariantList deviceList = devices(m_objects, adapter);

    if (m_bluetoothAvailable != available) {
        m_bluetoothAvailable = available;
        emit bluetoothAvailableChanged();
    }

    if (m_bluetoothEnabled != enabled) {
        m_bluetoothEnabled = enabled;
        emit bluetoothEnabledChanged();
    }

    if (m_bluetoothControllerName != controllerName) {
        m_bluetoothControllerName = controllerName;
        emit bluetoothControllerNameChanged();
    }

    if (m_bluetoothDevices != deviceList) {
        m_bluetoothDevices = deviceList;
        emit bluetoothDevicesChanged();
    }
}

// ============================================================
// Actions
// ============================================================

void BluetoothControl::setBluetoothEnabled(bool enabled)
{
    if (!m_bluetoothAvailable)
        return;

    // Rien à faire si on est déjà dans l'état demandé.
    if (m_bluetoothEnabled == enabled)
        return;

    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(BluezService),
        adapterPath(m_objects),
        QString::fromLatin1(PropertiesInterface),
        QStringLiteral("Set")
    );

    message
        << AdapterInterface
        << QStringLiteral("Powered")
        << QVariant::fromValue(QDBusVariant(enabled));

    message.setInteractiveAuthorizationAllowed(true);

    // Le nouvel état arrive par PropertiesChanged : on ne suppose
    // jamais que l'appel a réussi.
    callAsync(
        this,
        message,
        QStringLiteral("impossible de modifier le Bluetooth:")
    );
}

void BluetoothControl::toggleBluetooth()
{
    if (!m_bluetoothAvailable)
        return;

    setBluetoothEnabled(!m_bluetoothEnabled);
}

void BluetoothControl::callDevice(
    const QString &address,
    const QString &method
)
{
    const QString path = devicePath(m_objects, adapterPath(m_objects), address);

    if (path.isEmpty()) {
        qWarning()
            << "Nashi BluetoothControl: appareil inconnu:"
            << address;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(BluezService),
        path,
        DeviceInterface,
        method
    );

    message.setInteractiveAuthorizationAllowed(true);

    callAsync(
        this,
        message,
        QStringLiteral("échec de %1 pour %2:").arg(method, address),
        DeviceCallTimeoutMs
    );
}

void BluetoothControl::connectBluetoothDevice(const QString &address)
{
    if (!m_bluetoothAvailable || !m_bluetoothEnabled)
        return;

    callDevice(address, QStringLiteral("Connect"));
}

void BluetoothControl::disconnectBluetoothDevice(const QString &address)
{
    if (!m_bluetoothAvailable)
        return;

    callDevice(address, QStringLiteral("Disconnect"));
}
