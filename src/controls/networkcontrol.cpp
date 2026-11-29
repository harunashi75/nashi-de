#include "networkcontrol.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDebug>
#include <QSharedPointer>

namespace
{
constexpr auto NmService = "org.freedesktop.NetworkManager";
constexpr auto NmPath = "/org/freedesktop/NetworkManager";
constexpr auto NmInterface = "org.freedesktop.NetworkManager";
constexpr auto NmDeviceInterface = "org.freedesktop.NetworkManager.Device";
constexpr auto NmActiveInterface =
    "org.freedesktop.NetworkManager.Connection.Active";
constexpr auto PropertiesInterface = "org.freedesktop.DBus.Properties";

// NMDeviceType
constexpr uint DeviceTypeEthernet = 1;
constexpr uint DeviceTypeWifi = 2;

// NMDeviceState : NM_DEVICE_STATE_ACTIVATED (« connected » dans nmcli)
constexpr uint DeviceStateActivated = 100;

QDBusMessage propertiesCall(
    const QString &path,
    const QString &method
)
{
    return QDBusMessage::createMethodCall(
        QString::fromLatin1(NmService),
        path,
        QString::fromLatin1(PropertiesInterface),
        method
    );
}

// Lance un appel asynchrone et appelle `done` avec le watcher une fois
// la réponse reçue. Le watcher est détruit ensuite automatiquement.
template<typename Callback>
void callAsync(
    QObject *context,
    const QDBusMessage &message,
    Callback done
)
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(message),
        context
    );

    QObject::connect(
        watcher,
        &QDBusPendingCallWatcher::finished,
        context,
        [watcher, done]()
        {
            watcher->deleteLater();
            done(*watcher);
        }
    );
}
}

// Une relecture complète de l'état : NetworkManager, puis chaque
// interface, puis le nom de la connexion Wi-Fi active.
struct NetworkControl::Refresh
{
    quint64 generation = 0;
    int pendingDevices = 0;

    bool networkAvailable = false;
    bool wifiAvailable = false;
    bool wifiEnabled = false;
    bool wifiConnected = false;
    bool ethernetConnected = false;

    QString wifiActiveConnection;
};

NetworkControl::NetworkControl(QObject *parent)
    : QObject(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(100);

    connect(
        &m_refreshTimer,
        &QTimer::timeout,
        this,
        &NetworkControl::refresh
    );

    QDBusConnection bus = QDBusConnection::systemBus();

    if (!bus.isConnected()) {
        qWarning()
            << "Nashi NetworkControl:"
            << "bus système D-Bus indisponible";
        return;
    }

    // Chemin vide : tous les objets de NetworkManager. Le filtrage par
    // interface se fait dans onPropertiesChanged().
    bus.connect(
        QString::fromLatin1(NmService),
        QString(),
        QString::fromLatin1(PropertiesInterface),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onPropertiesChanged(QDBusMessage))
    );

    // NetworkManager démarré, arrêté ou redémarré
    m_serviceWatcher = new QDBusServiceWatcher(
        QString::fromLatin1(NmService),
        bus,
        QDBusServiceWatcher::WatchForOwnerChange,
        this
    );

    connect(
        m_serviceWatcher,
        &QDBusServiceWatcher::serviceOwnerChanged,
        this,
        &NetworkControl::scheduleRefresh
    );

    refresh();
}

QString NetworkControl::networkType() const
{
    return m_networkType;
}

bool NetworkControl::networkAvailable() const
{
    return m_networkAvailable;
}

bool NetworkControl::wifiAvailable() const
{
    return m_wifiAvailable;
}

bool NetworkControl::wifiEnabled() const
{
    return m_wifiEnabled;
}

bool NetworkControl::networkConnected() const
{
    return m_networkConnected;
}

QString NetworkControl::ssid() const
{
    return m_ssid;
}

void NetworkControl::onPropertiesChanged(const QDBusMessage &message)
{
    const QString iface =
        message.arguments().value(0).toString();

    // Ignore le bruit (force du signal des points d'accès,
    // statistiques…) : seuls ces objets changent l'état affiché.
    if (
        iface == QLatin1String(NmInterface)
        || iface == QLatin1String(NmDeviceInterface)
        || iface == QLatin1String(NmActiveInterface)
    ) {
        scheduleRefresh();
    }
}

void NetworkControl::scheduleRefresh()
{
    m_refreshTimer.start();
}

void NetworkControl::refresh()
{
    auto state = QSharedPointer<Refresh>::create();
    state->generation = ++m_generation;

    QDBusMessage message = propertiesCall(
        QString::fromLatin1(NmPath),
        QStringLiteral("GetAll")
    );

    message << QString::fromLatin1(NmInterface);

    callAsync(this, message, [this, state](QDBusPendingCallWatcher &call)
    {
        if (state->generation != m_generation)
            return;

        const QDBusPendingReply<QVariantMap> reply = call;

        if (reply.isError()) {
            // NetworkManager absent : tout est indisponible
            finishRefresh(state);
            return;
        }

        const QVariantMap props = reply.value();

        state->networkAvailable = true;
        state->wifiEnabled =
            props.value(QStringLiteral("WirelessEnabled")).toBool();

        const QList<QDBusObjectPath> devices =
            qdbus_cast<QList<QDBusObjectPath>>(
                props.value(QStringLiteral("Devices"))
            );

        if (devices.isEmpty()) {
            finishRefresh(state);
            return;
        }

        state->pendingDevices = int(devices.size());

        for (const QDBusObjectPath &device : devices) {
            QDBusMessage deviceMessage = propertiesCall(
                device.path(),
                QStringLiteral("GetAll")
            );

            deviceMessage << QString::fromLatin1(NmDeviceInterface);

            callAsync(
                this,
                deviceMessage,
                [this, state](QDBusPendingCallWatcher &deviceCall)
                {
                    if (state->generation != m_generation)
                        return;

                    const QDBusPendingReply<QVariantMap> deviceReply =
                        deviceCall;

                    if (!deviceReply.isError()) {
                        const QVariantMap device = deviceReply.value();

                        const uint type =
                            device.value(QStringLiteral("DeviceType"))
                                .toUInt();

                        const bool activated =
                            device.value(QStringLiteral("State")).toUInt()
                            == DeviceStateActivated;

                        if (type == DeviceTypeWifi) {
                            state->wifiAvailable = true;

                            if (activated && !state->wifiConnected) {
                                state->wifiConnected = true;
                                state->wifiActiveConnection =
                                    qdbus_cast<QDBusObjectPath>(
                                        device.value(QStringLiteral(
                                            "ActiveConnection"
                                        ))
                                    ).path();
                            }
                        }

                        if (type == DeviceTypeEthernet && activated)
                            state->ethernetConnected = true;
                    }

                    if (--state->pendingDevices == 0)
                        finishRefresh(state);
                }
            );
        }
    });
}

void NetworkControl::finishRefresh(const QSharedPointer<Refresh> &refresh)
{
    State state;

    state.networkAvailable = refresh->networkAvailable;
    state.wifiAvailable = refresh->wifiAvailable;
    state.wifiEnabled = refresh->wifiEnabled;
    state.networkConnected =
        refresh->ethernetConnected || refresh->wifiConnected;

    // Ethernet est prioritaire pour l'état principal si les deux
    // sont connectés en même temps.
    if (refresh->ethernetConnected)
        state.networkType = QStringLiteral("Wired");
    else if (refresh->wifiConnected)
        state.networkType = QStringLiteral("Wi-Fi");

    const QString activePath = refresh->wifiActiveConnection;

    if (
        !refresh->wifiConnected
        || activePath.isEmpty()
        || activePath == QLatin1String("/")
    ) {
        publish(state);
        return;
    }

    // Nom de la connexion Wi-Fi active (colonne CONNECTION de nmcli)
    QDBusMessage message = propertiesCall(
        activePath,
        QStringLiteral("Get")
    );

    message
        << QString::fromLatin1(NmActiveInterface)
        << QStringLiteral("Id");

    callAsync(this, message, [this, refresh, state](QDBusPendingCallWatcher &call)
    {
        if (refresh->generation != m_generation)
            return;

        const QDBusPendingReply<QDBusVariant> reply = call;

        State withSsid = state;

        if (!reply.isError())
            withSsid.ssid = reply.value().variant().toString();

        publish(withSsid);
    });
}

void NetworkControl::publish(const State &state)
{
    if (m_networkAvailable != state.networkAvailable) {
        m_networkAvailable = state.networkAvailable;
        emit networkAvailableChanged();
    }

    if (m_wifiAvailable != state.wifiAvailable) {
        m_wifiAvailable = state.wifiAvailable;
        emit wifiAvailableChanged();
    }

    if (m_wifiEnabled != state.wifiEnabled) {
        m_wifiEnabled = state.wifiEnabled;
        emit wifiEnabledChanged();
    }

    if (m_networkConnected != state.networkConnected) {
        m_networkConnected = state.networkConnected;
        emit networkConnectedChanged();
    }

    if (m_networkType != state.networkType) {
        m_networkType = state.networkType;
        emit networkTypeChanged();
    }

    if (m_ssid != state.ssid) {
        m_ssid = state.ssid;
        emit ssidChanged();
    }
}

void NetworkControl::setWifiEnabled(bool enabled)
{
    // Aucun adaptateur Wi-Fi : Nashi ne tente aucune action.
    if (!m_wifiAvailable)
        return;

    QDBusMessage message = propertiesCall(
        QString::fromLatin1(NmPath),
        QStringLiteral("Set")
    );

    message
        << QString::fromLatin1(NmInterface)
        << QStringLiteral("WirelessEnabled")
        << QVariant::fromValue(QDBusVariant(enabled));

    // Laisse polkit demander une authentification si nécessaire
    message.setInteractiveAuthorizationAllowed(true);

    callAsync(this, message, [this](QDBusPendingCallWatcher &call)
    {
        if (call.isError()) {
            qWarning()
                << "Nashi NetworkControl:"
                << "impossible de modifier le Wi-Fi:"
                << call.error().message();
        }

        // L'état réel arrive aussi par PropertiesChanged ; on relit
        // quand même pour ne jamais supposer que l'appel a réussi.
        scheduleRefresh();
    });
}

void NetworkControl::toggleWifi()
{
    if (!m_wifiAvailable)
        return;

    setWifiEnabled(!m_wifiEnabled);
}
