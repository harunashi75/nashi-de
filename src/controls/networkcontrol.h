#ifndef NETWORKCONTROL_H
#define NETWORKCONTROL_H

#include "controls/controllogic.h"

#include <QDBusMessage>
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QTimer>

class QDBusServiceWatcher;

// État réseau lu directement sur D-Bus auprès de NetworkManager.
// Tout est asynchrone : aucun appel ne bloque l'interface, et les
// mises à jour arrivent par les signaux de NetworkManager.
class NetworkControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        QString networkType
        READ networkType
        NOTIFY networkTypeChanged
    )

    Q_PROPERTY(
        bool networkAvailable
        READ networkAvailable
        NOTIFY networkAvailableChanged
    )

    Q_PROPERTY(
        bool wifiAvailable
        READ wifiAvailable
        NOTIFY wifiAvailableChanged
    )

    Q_PROPERTY(
        bool wifiEnabled
        READ wifiEnabled
        NOTIFY wifiEnabledChanged
    )

    Q_PROPERTY(
        bool networkConnected
        READ networkConnected
        NOTIFY networkConnectedChanged
    )

    Q_PROPERTY(
        QString ssid
        READ ssid
        NOTIFY ssidChanged
    )

public:
    explicit NetworkControl(QObject *parent = nullptr);

    QString networkType() const;

    bool networkAvailable() const;
    bool wifiAvailable() const;
    bool wifiEnabled() const;
    bool networkConnected() const;

    QString ssid() const;

    Q_INVOKABLE void setWifiEnabled(bool enabled);
    Q_INVOKABLE void toggleWifi();

signals:
    void networkTypeChanged();
    void networkAvailableChanged();
    void wifiAvailableChanged();
    void wifiEnabledChanged();
    void networkConnectedChanged();
    void ssidChanged();

private slots:
    void onPropertiesChanged(const QDBusMessage &message);

private:
    struct State
    {
        bool networkAvailable = false;
        bool wifiAvailable = false;
        bool wifiEnabled = false;
        bool networkConnected = false;
        QString networkType = QStringLiteral("Disconnected");
        QString ssid;
    };

    struct Refresh;

    bool m_networkAvailable = false;
    bool m_wifiAvailable = false;
    bool m_wifiEnabled = false;
    bool m_networkConnected = false;

    QString m_networkType =
        QStringLiteral("Disconnected");

    QString m_ssid;

    // Regroupe les rafales de signaux en une seule relecture
    QTimer m_refreshTimer;

    // Ignore les réponses d'une relecture dépassée
    quint64 m_generation = 0;

    QDBusServiceWatcher *m_serviceWatcher = nullptr;

    void scheduleRefresh();
    void refresh();
    void finishRefresh(const QSharedPointer<Refresh> &refresh);
    void publish(const State &state);
};

#endif // NETWORKCONTROL_H
