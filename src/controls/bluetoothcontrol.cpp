#include "bluetoothcontrol.h"

#include <QCollator>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDebug>

#include <algorithm>

namespace
{
constexpr auto BluezService = "org.bluez";
constexpr auto AdapterInterface = "org.bluez.Adapter1";
constexpr auto DeviceInterface = "org.bluez.Device1";
constexpr auto BatteryInterface = "org.bluez.Battery1";
constexpr auto ObjectManagerInterface = "org.freedesktop.DBus.ObjectManager";
constexpr auto PropertiesInterface = "org.freedesktop.DBus.Properties";

// La connexion à un appareil peut prendre du temps (appairage audio…)
constexpr int DeviceCallTimeoutMs = 30000;

bool isTracked(const QString &iface)
{
    return iface == QLatin1String(AdapterInterface)
        || iface == QLatin1String(DeviceInterface)
        || iface == QLatin1String(BatteryInterface);
}

// a{sa{sv}} : interfaces d'un objet et leurs propriétés
QMap<QString, QVariantMap> readInterfaces(const QVariant &value)
{
    QMap<QString, QVariantMap> interfaces;

    if (value.canConvert<QDBusArgument>())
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

                    mergeInterfaces(path.path(), interfaces);
                }

                arg.endMap();
            }

            publish();
        }
    );
}

void BluetoothControl::mergeInterfaces(
    const QString &path,
    const Interfaces &interfaces
)
{
    for (auto it = interfaces.cbegin(); it != interfaces.cend(); ++it) {
        if (isTracked(it.key()))
            m_objects[path][it.key()] = it.value();
    }
}

void BluetoothControl::onInterfacesAdded(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();

    if (args.size() < 2)
        return;

    const QString path =
        args.at(0).value<QDBusObjectPath>().path();

    mergeInterfaces(path, readInterfaces(args.at(1)));
    publish();
}

void BluetoothControl::onInterfacesRemoved(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();

    if (args.size() < 2)
        return;

    const QString path =
        args.at(0).value<QDBusObjectPath>().path();

    auto object = m_objects.find(path);

    if (object == m_objects.end())
        return;

    const QStringList removed = args.at(1).toStringList();

    for (const QString &iface : removed)
        object->remove(iface);

    if (object->isEmpty())
        m_objects.erase(object);

    publish();
}

void BluetoothControl::onPropertiesChanged(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();

    if (args.size() < 3)
        return;

    const QString iface = args.at(0).toString();

    auto object = m_objects.find(message.path());

    if (object == m_objects.end() || !object->contains(iface))
        return;

    QVariantMap &props = (*object)[iface];

    const QVariantMap changed = qdbus_cast<QVariantMap>(args.at(1));

    for (auto it = changed.cbegin(); it != changed.cend(); ++it)
        props.insert(it.key(), it.value());

    const QStringList invalidated = args.at(2).toStringList();

    for (const QString &key : invalidated)
        props.remove(key);

    publish();
}

// ============================================================
// Lecture de l'état
// ============================================================

QString BluetoothControl::adapterPath() const
{
    // Premier contrôleur (hci0 avant hci1), comme bluetoothctl
    for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it) {
        if (it->contains(QString::fromLatin1(AdapterInterface)))
            return it.key();
    }

    return {};
}

QString BluetoothControl::devicePath(const QString &address) const
{
    const QString adapter = adapterPath();

    for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it) {
        const QVariantMap device =
            it->value(QString::fromLatin1(DeviceInterface));

        if (device.isEmpty())
            continue;

        if (
            device.value(QStringLiteral("Adapter"))
                .value<QDBusObjectPath>().path() == adapter
            && device.value(QStringLiteral("Address")).toString()
                .compare(address, Qt::CaseInsensitive) == 0
        ) {
            return it.key();
        }
    }

    return {};
}

void BluetoothControl::publish()
{
    const QString adapter = adapterPath();

    const bool available = !adapter.isEmpty();
    bool enabled = false;
    QString controllerName;
    QVariantList devices;

    if (available) {
        const QVariantMap props =
            m_objects.value(adapter)
                .value(QString::fromLatin1(AdapterInterface));

        enabled = props.value(QStringLiteral("Powered")).toBool();
        controllerName = props.value(QStringLiteral("Alias")).toString();

        for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it) {
            const QVariantMap device =
                it->value(QString::fromLatin1(DeviceInterface));

            if (device.isEmpty())
                continue;

            if (
                device.value(QStringLiteral("Adapter"))
                    .value<QDBusObjectPath>().path() != adapter
            ) {
                continue;
            }

            const QString address =
                device.value(QStringLiteral("Address")).toString();

            QString name = device.value(QStringLiteral("Alias")).toString();

            if (name.isEmpty())
                name = device.value(QStringLiteral("Name")).toString();

            if (name.isEmpty())
                name = address;

            const QVariantMap batteryProps =
                it->value(QString::fromLatin1(BatteryInterface));

            const int battery =
                batteryProps.contains(QStringLiteral("Percentage"))
                    ? batteryProps.value(QStringLiteral("Percentage")).toInt()
                    : -1;

            devices.append(QVariantMap {
                { QStringLiteral("address"), address },
                { QStringLiteral("name"), name },
                { QStringLiteral("icon"),
                  device.value(QStringLiteral("Icon")).toString() },
                { QStringLiteral("paired"),
                  device.value(QStringLiteral("Paired")).toBool() },
                { QStringLiteral("trusted"),
                  device.value(QStringLiteral("Trusted")).toBool() },
                { QStringLiteral("connected"),
                  device.value(QStringLiteral("Connected")).toBool() },
                { QStringLiteral("battery"), battery },
            });
        }

        // Ordre stable : la liste ne saute pas quand un appareil
        // se connecte pendant qu'on clique dessus.
        QCollator collator;
        collator.setCaseSensitivity(Qt::CaseInsensitive);

        std::stable_sort(
            devices.begin(),
            devices.end(),
            [&collator](const QVariant &a, const QVariant &b)
            {
                return collator.compare(
                    a.toMap().value(QStringLiteral("name")).toString(),
                    b.toMap().value(QStringLiteral("name")).toString()
                ) < 0;
            }
        );
    }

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

    if (m_bluetoothDevices != devices) {
        m_bluetoothDevices = devices;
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
        adapterPath(),
        QString::fromLatin1(PropertiesInterface),
        QStringLiteral("Set")
    );

    message
        << QString::fromLatin1(AdapterInterface)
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
    const QString path = devicePath(address.trimmed());

    if (path.isEmpty()) {
        qWarning()
            << "Nashi BluetoothControl: appareil inconnu:"
            << address;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(BluezService),
        path,
        QString::fromLatin1(DeviceInterface),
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
