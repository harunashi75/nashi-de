#include "wifinetworks.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDebug>
#include <QSharedPointer>

#include <algorithm>

Q_DECLARE_METATYPE(WifiNetworks::Settings)

namespace
{
constexpr auto NmService = "org.freedesktop.NetworkManager";
constexpr auto NmPath = "/org/freedesktop/NetworkManager";
constexpr auto NmInterface = "org.freedesktop.NetworkManager";
constexpr auto DeviceInterface = "org.freedesktop.NetworkManager.Device";
constexpr auto WirelessInterface = "org.freedesktop.NetworkManager.Device.Wireless";
constexpr auto ApInterface = "org.freedesktop.NetworkManager.AccessPoint";
constexpr auto SettingsPath = "/org/freedesktop/NetworkManager/Settings";
constexpr auto SettingsInterface = "org.freedesktop.NetworkManager.Settings";
constexpr auto ConnectionInterface = "org.freedesktop.NetworkManager.Settings.Connection";
constexpr auto PropertiesInterface = "org.freedesktop.DBus.Properties";

constexpr uint DeviceTypeWifi = 2;

// NMDeviceState
constexpr uint StateDisconnected = 30;
constexpr uint StatePrepare = 40;
constexpr uint StateActivated = 100;
constexpr uint StateFailed = 120;

// NMDeviceStateReason : secrets refusés ou absents
constexpr uint ReasonNoSecrets = 7;
constexpr uint ReasonSupplicantDisconnect = 8;
constexpr uint ReasonSupplicantConfigFailed = 9;

// NM80211ApSecurityFlags (WpaFlags / RsnFlags)
constexpr uint KeyMgmtPsk = 0x100;
constexpr uint KeyMgmt8021x = 0x200;
constexpr uint KeyMgmtSae = 0x400;

// NM80211ApFlags
constexpr uint ApFlagPrivacy = 0x1;

QDBusMessage nmCall(const QString &path, const char *interface, const QString &method)
{
    return QDBusMessage::createMethodCall(
        QString::fromLatin1(NmService),
        path,
        QString::fromLatin1(interface),
        method
    );
}

QDBusMessage getProperty(const QString &path, const char *interface, const QString &name)
{
    QDBusMessage message = nmCall(path, PropertiesInterface, QStringLiteral("Get"));
    message << QString::fromLatin1(interface) << name;
    return message;
}

QDBusMessage getAllProperties(const QString &path, const char *interface)
{
    QDBusMessage message = nmCall(path, PropertiesInterface, QStringLiteral("GetAll"));
    message << QString::fromLatin1(interface);
    return message;
}

QList<QDBusObjectPath> objectPaths(const QDBusPendingCallWatcher &watcher)
{
    QDBusPendingReply<QList<QDBusObjectPath>> reply = watcher;
    return reply.isError() ? QList<QDBusObjectPath>() : reply.value();
}
}

// Relecture complète : points d'accès, point actif, connexions connues
struct WifiNetworks::Snapshot
{
    quint64 generation = 0;
    int pending = 0;

    QString activeAp;
    QMap<QString, QVariantMap> accessPoints;    // chemin -> propriétés
    QMap<QString, QString> known;               // SSID -> connexion
};

WifiNetworks::WifiNetworks(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<Settings>();
    qDBusRegisterMetaType<QList<QDBusObjectPath>>();

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(300);
    connect(&m_refreshTimer, &QTimer::timeout, this, &WifiNetworks::refresh);

    // RequestScan répond tout de suite ; les résultats arrivent dans
    // les secondes qui suivent.
    m_scanTimer.setSingleShot(true);
    m_scanTimer.setInterval(4000);
    connect(&m_scanTimer, &QTimer::timeout, this, [this]()
    {
        m_scanning = false;
        emit scanningChanged();
        refresh();
    });

    QDBusConnection bus = QDBusConnection::systemBus();

    if (!bus.isConnected()) {
        qWarning() << "Nashi WifiNetworks: bus système D-Bus indisponible";
        return;
    }

    // Tout changement de propriété chez NetworkManager (force du
    // signal, point actif, nouvelles connexions…) : relecture groupée
    bus.connect(
        QString::fromLatin1(NmService),
        QString(),
        QString::fromLatin1(PropertiesInterface),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onPropertiesChanged())
    );

    findDevice();
}

bool WifiNetworks::available() const
{
    return !m_device.isEmpty();
}

QVariantList WifiNetworks::networks() const
{
    return m_networks;
}

bool WifiNetworks::scanning() const
{
    return m_scanning;
}

QString WifiNetworks::connectingSsid() const
{
    return m_connectingSsid;
}

void WifiNetworks::call(
    const QDBusMessage &message,
    std::function<void(const QDBusPendingCallWatcher &)> done
)
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(message),
        this
    );

    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, done]()
    {
        watcher->deleteLater();
        done(*watcher);
    });
}

// ============================================================
// Lecture
// ============================================================

void WifiNetworks::findDevice()
{
    call(nmCall(QString::fromLatin1(NmPath), NmInterface, QStringLiteral("GetDevices")),
         [this](const QDBusPendingCallWatcher &watcher)
    {
        for (const QDBusObjectPath &path : objectPaths(watcher)) {
            call(getProperty(path.path(), DeviceInterface, QStringLiteral("DeviceType")),
                 [this, path](const QDBusPendingCallWatcher &typeWatcher)
            {
                QDBusPendingReply<QDBusVariant> reply = typeWatcher;

                if (reply.isError() || !m_device.isEmpty()
                    || reply.value().variant().toUInt() != DeviceTypeWifi) {
                    return;
                }

                m_device = path.path();
                emit availableChanged();

                QDBusConnection::systemBus().connect(
                    QString::fromLatin1(NmService),
                    m_device,
                    QString::fromLatin1(DeviceInterface),
                    QStringLiteral("StateChanged"),
                    this,
                    SLOT(onDeviceStateChanged(uint,uint,uint))
                );

                refresh();
            });
        }
    });
}

void WifiNetworks::onPropertiesChanged()
{
    scheduleRefresh();
}

void WifiNetworks::scheduleRefresh()
{
    if (!m_device.isEmpty())
        m_refreshTimer.start();
}

void WifiNetworks::refresh()
{
    if (m_device.isEmpty())
        return;

    auto snapshot = QSharedPointer<Snapshot>::create();
    snapshot->generation = ++m_generation;

    // 3 lectures en parallèle ; la dernière arrivée publie
    snapshot->pending = 3;

    auto finishOne = [this, snapshot]()
    {
        if (--snapshot->pending == 0 && snapshot->generation == m_generation)
            publish(*snapshot);
    };

    // 1. Point d'accès actif
    call(getProperty(m_device, WirelessInterface, QStringLiteral("ActiveAccessPoint")),
         [snapshot, finishOne](const QDBusPendingCallWatcher &watcher)
    {
        QDBusPendingReply<QDBusVariant> reply = watcher;

        if (!reply.isError())
            snapshot->activeAp = qvariant_cast<QDBusObjectPath>(reply.value().variant()).path();

        finishOne();
    });

    // 2. Points d'accès visibles, puis leurs propriétés
    call(nmCall(m_device, WirelessInterface, QStringLiteral("GetAllAccessPoints")),
         [this, snapshot, finishOne](const QDBusPendingCallWatcher &watcher)
    {
        const QList<QDBusObjectPath> aps = objectPaths(watcher);

        snapshot->pending += aps.size();

        for (const QDBusObjectPath &ap : aps) {
            call(getAllProperties(ap.path(), ApInterface),
                 [snapshot, ap, finishOne](const QDBusPendingCallWatcher &apWatcher)
            {
                QDBusPendingReply<QVariantMap> reply = apWatcher;

                if (!reply.isError())
                    snapshot->accessPoints.insert(ap.path(), reply.value());

                finishOne();
            });
        }

        finishOne();
    });

    // 3. Connexions Wi-Fi enregistrées (SSID -> chemin)
    call(nmCall(QString::fromLatin1(SettingsPath), SettingsInterface, QStringLiteral("ListConnections")),
         [this, snapshot, finishOne](const QDBusPendingCallWatcher &watcher)
    {
        const QList<QDBusObjectPath> connections = objectPaths(watcher);

        snapshot->pending += connections.size();

        for (const QDBusObjectPath &connection : connections) {
            call(nmCall(connection.path(), ConnectionInterface, QStringLiteral("GetSettings")),
                 [snapshot, connection, finishOne](const QDBusPendingCallWatcher &settingsWatcher)
            {
                QDBusPendingReply<Settings> reply = settingsWatcher;

                if (!reply.isError()) {
                    const Settings settings = reply.value();
                    const QByteArray ssid = settings
                        .value(QStringLiteral("802-11-wireless"))
                        .value(QStringLiteral("ssid")).toByteArray();

                    if (!ssid.isEmpty())
                        snapshot->known.insert(QString::fromUtf8(ssid), connection.path());
                }

                finishOne();
            });
        }

        finishOne();
    });
}

void WifiNetworks::publish(const Snapshot &snapshot)
{
    // Un réseau = un SSID : on garde le point d'accès le plus fort
    struct Network
    {
        QString ssid;
        int strength = 0;
        bool secured = false;
        bool enterprise = false;
        bool saeOnly = false;
        bool active = false;
    };

    QMap<QString, Network> bySsid;
    QMap<QString, QString> bestAp;

    for (auto it = snapshot.accessPoints.cbegin(); it != snapshot.accessPoints.cend(); ++it) {
        const QVariantMap &props = it.value();
        const QString ssid = QString::fromUtf8(props.value(QStringLiteral("Ssid")).toByteArray());

        // Réseau masqué : pas de nom à afficher
        if (ssid.isEmpty())
            continue;

        const int strength = props.value(QStringLiteral("Strength")).toInt();
        const uint security = props.value(QStringLiteral("WpaFlags")).toUInt()
                              | props.value(QStringLiteral("RsnFlags")).toUInt();

        Network &network = bySsid[ssid];
        network.ssid = ssid;
        network.active = network.active || it.key() == snapshot.activeAp;
        network.secured = network.secured || security != 0
                          || (props.value(QStringLiteral("Flags")).toUInt() & ApFlagPrivacy);
        network.enterprise = network.enterprise || (security & KeyMgmt8021x);
        network.saeOnly = (security & KeyMgmtSae) && !(security & KeyMgmtPsk);

        if (strength >= network.strength) {
            network.strength = strength;
            bestAp.insert(ssid, it.key());
        }
    }

    QList<Network> sorted = bySsid.values();

    std::sort(sorted.begin(), sorted.end(), [&snapshot](const Network &a, const Network &b)
    {
        if (a.active != b.active)
            return a.active;

        const bool aKnown = snapshot.known.contains(a.ssid);
        const bool bKnown = snapshot.known.contains(b.ssid);

        if (aKnown != bKnown)
            return aKnown;

        return a.strength > b.strength;
    });

    QVariantList list;

    for (const Network &network : sorted) {
        list.append(QVariantMap {
            { QStringLiteral("ssid"), network.ssid },
            { QStringLiteral("strength"), network.strength },
            { QStringLiteral("secured"), network.secured },
            { QStringLiteral("enterprise"), network.enterprise },
            { QStringLiteral("saeOnly"), network.saeOnly },
            { QStringLiteral("active"), network.active },
            { QStringLiteral("known"), snapshot.known.contains(network.ssid) },
        });
    }

    m_known = snapshot.known;
    m_bestAp = bestAp;

    if (list != m_networks) {
        m_networks = list;
        emit networksChanged();
    }
}

// ============================================================
// Actions
// ============================================================

void WifiNetworks::scan()
{
    if (m_device.isEmpty() || m_scanning)
        return;

    QDBusMessage message = nmCall(m_device, WirelessInterface, QStringLiteral("RequestScan"));
    message << QVariantMap();

    m_scanning = true;
    emit scanningChanged();
    m_scanTimer.start();

    // Erreur fréquente et sans gravité : « scan déjà en cours »
    call(message, [](const QDBusPendingCallWatcher &) {});
}

void WifiNetworks::setConnectingSsid(const QString &ssid)
{
    if (m_connectingSsid == ssid)
        return;

    m_connectingSsid = ssid;
    emit connectingSsidChanged();
}

void WifiNetworks::connectTo(const QString &ssid, const QString &password)
{
    if (m_device.isEmpty() || ssid.isEmpty())
        return;

    // Réseau déjà enregistré : NetworkManager connaît le mot de passe
    if (m_known.contains(ssid)) {
        QDBusMessage message = nmCall(QString::fromLatin1(NmPath), NmInterface,
                                      QStringLiteral("ActivateConnection"));
        message << QVariant::fromValue(QDBusObjectPath(m_known.value(ssid)))
                << QVariant::fromValue(QDBusObjectPath(m_device))
                << QVariant::fromValue(QDBusObjectPath(QStringLiteral("/")));

        m_newConnection.clear();
        setConnectingSsid(ssid);

        call(message, [this](const QDBusPendingCallWatcher &watcher)
        {
            if (watcher.isError()) {
                setConnectingSsid({});
                emit errorOccurred(QStringLiteral("Connexion impossible : %1")
                                       .arg(watcher.error().message()));
            }
        });

        return;
    }

    // Nouveau réseau : on crée la connexion d'après son point d'accès
    const QString ap = m_bestAp.value(ssid);
    QVariantMap network;

    for (const QVariant &item : std::as_const(m_networks)) {
        if (item.toMap().value(QStringLiteral("ssid")).toString() == ssid)
            network = item.toMap();
    }

    if (network.value(QStringLiteral("enterprise")).toBool()) {
        emit errorOccurred(QStringLiteral(
            "Les réseaux d'entreprise (802.1X) ne sont pas encore pris en charge."));
        return;
    }

    Settings settings;
    settings[QStringLiteral("connection")] = {
        { QStringLiteral("id"), ssid },
        { QStringLiteral("type"), QStringLiteral("802-11-wireless") },
    };
    settings[QStringLiteral("802-11-wireless")] = {
        { QStringLiteral("ssid"), ssid.toUtf8() },
    };

    if (network.value(QStringLiteral("secured")).toBool()) {
        if (password.isEmpty()) {
            emit errorOccurred(QStringLiteral("Ce réseau demande un mot de passe."));
            return;
        }

        // WPA3 seul : SAE ; sinon WPA2 (PSK), que les box en mode mixte
        // WPA2/WPA3 acceptent aussi
        const bool saeOnly = network.value(QStringLiteral("saeOnly")).toBool();

        settings[QStringLiteral("802-11-wireless-security")] = {
            { QStringLiteral("key-mgmt"),
              saeOnly ? QStringLiteral("sae") : QStringLiteral("wpa-psk") },
            { QStringLiteral("psk"), password },
        };
    }

    QDBusMessage message = nmCall(QString::fromLatin1(NmPath), NmInterface,
                                  QStringLiteral("AddAndActivateConnection"));
    message << QVariant::fromValue(settings)
            << QVariant::fromValue(QDBusObjectPath(m_device))
            << QVariant::fromValue(QDBusObjectPath(ap.isEmpty() ? QStringLiteral("/") : ap));

    setConnectingSsid(ssid);

    call(message, [this](const QDBusPendingCallWatcher &watcher)
    {
        QDBusPendingReply<QDBusObjectPath, QDBusObjectPath> reply = watcher;

        if (reply.isError()) {
            setConnectingSsid({});
            emit errorOccurred(QStringLiteral("Connexion impossible : %1")
                                   .arg(reply.error().message()));
            return;
        }

        m_newConnection = reply.argumentAt<0>().path();
    });
}

void WifiNetworks::onDeviceStateChanged(uint newState, uint oldState, uint reason)
{
    Q_UNUSED(oldState)

    if (newState == StateActivated) {
        m_newConnection.clear();
        setConnectingSsid({});
        return;
    }

    if (newState == StateFailed) {
        const bool badSecret = reason == ReasonNoSecrets
                               || reason == ReasonSupplicantDisconnect
                               || reason == ReasonSupplicantConfigFailed;

        if (!m_connectingSsid.isEmpty()) {
            emit errorOccurred(badSecret
                ? QStringLiteral("Connexion à « %1 » impossible : mot de passe incorrect ?")
                      .arg(m_connectingSsid)
                : QStringLiteral("Connexion à « %1 » impossible.").arg(m_connectingSsid));
        }

        // Connexion toute neuve qui échoue : on ne la garde pas
        if (!m_newConnection.isEmpty()) {
            deleteConnection(m_newConnection);
            m_newConnection.clear();
        }

        setConnectingSsid({});
        return;
    }

    // Retombé à « déconnecté » sans passer par un échec
    if (newState <= StateDisconnected)
        setConnectingSsid({});
}

void WifiNetworks::disconnectWifi()
{
    if (m_device.isEmpty())
        return;

    call(nmCall(m_device, DeviceInterface, QStringLiteral("Disconnect")),
         [this](const QDBusPendingCallWatcher &watcher)
    {
        if (watcher.isError()) {
            emit errorOccurred(QStringLiteral("Déconnexion impossible : %1")
                                   .arg(watcher.error().message()));
        }
    });
}

void WifiNetworks::deleteConnection(const QString &path)
{
    call(nmCall(path, ConnectionInterface, QStringLiteral("Delete")),
         [this](const QDBusPendingCallWatcher &watcher)
    {
        if (watcher.isError()) {
            emit errorOccurred(QStringLiteral("Impossible d'oublier ce réseau : %1")
                                   .arg(watcher.error().message()));
        }

        scheduleRefresh();
    });
}

void WifiNetworks::forget(const QString &ssid)
{
    const QString path = m_known.value(ssid);

    if (!path.isEmpty())
        deleteConnection(path);
}
