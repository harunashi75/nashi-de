#ifndef WIFINETWORKS_H
#define WIFINETWORKS_H

#include <QDBusPendingCallWatcher>
#include <QMap>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

// Réseaux Wi-Fi à proximité et connexion, via NetworkManager (D-Bus,
// bus système). Complète NetworkControl (état global, interrupteur
// Wi-Fi) pour la page Réseau des Réglages.
//
// Chaque réseau de `networks` est une map :
//   { ssid, strength (0-100), secured, active, known, enterprise }
// triée : réseau actif, puis réseaux connus, puis par signal.
//
// Tout est asynchrone ; la liste suit les signaux de NetworkManager.
class WifiNetworks : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QVariantList networks READ networks NOTIFY networksChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)

    // SSID en cours de connexion ("" sinon)
    Q_PROPERTY(QString connectingSsid READ connectingSsid NOTIFY connectingSsidChanged)

public:
    // Réglages d'une connexion NetworkManager : a{sa{sv}}
    using Settings = QMap<QString, QVariantMap>;

    explicit WifiNetworks(QObject *parent = nullptr);

    bool available() const;
    QVariantList networks() const;
    bool scanning() const;
    QString connectingSsid() const;

    // Demande à la carte Wi-Fi de chercher les réseaux
    Q_INVOKABLE void scan();

    // Réseau connu : réactive la connexion enregistrée. Sinon en crée
    // une (mot de passe obligatoire si le réseau est protégé).
    Q_INVOKABLE void connectTo(const QString &ssid, const QString &password = {});

    Q_INVOKABLE void disconnectWifi();

    // Supprime la connexion enregistrée (mot de passe compris)
    Q_INVOKABLE void forget(const QString &ssid);

signals:
    void availableChanged();
    void networksChanged();
    void scanningChanged();
    void connectingSsidChanged();

    // Échec d'une action (message lisible, en français)
    void errorOccurred(const QString &message);

private slots:
    void onPropertiesChanged();
    void onDeviceStateChanged(uint newState, uint oldState, uint reason);

private:
    struct Snapshot;

    QString m_device;           // interface Wi-Fi (chemin D-Bus)
    QVariantList m_networks;
    bool m_scanning = false;
    QString m_connectingSsid;

    // SSID -> connexion enregistrée
    QMap<QString, QString> m_known;

    // SSID -> point d'accès le plus fort (pour AddAndActivateConnection)
    QMap<QString, QString> m_bestAp;

    // Connexion créée par la dernière tentative : supprimée si elle
    // échoue (mauvais mot de passe), pour ne pas rester en mémoire
    QString m_newConnection;

    QTimer m_refreshTimer;
    QTimer m_scanTimer;
    quint64 m_generation = 0;

    void findDevice();
    void scheduleRefresh();
    void refresh();
    void publish(const Snapshot &snapshot);
    void setConnectingSsid(const QString &ssid);
    void deleteConnection(const QString &path);

    void call(
        const QDBusMessage &message,
        std::function<void(const QDBusPendingCallWatcher &)> done
    );
};

#endif // WIFINETWORKS_H
