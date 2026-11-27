#ifndef NETWORKCONTROL_H
#define NETWORKCONTROL_H

#include <QObject>
#include <QProcess>
#include <QString>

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
    ~NetworkControl() override;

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

private:
    bool m_networkAvailable = false;
    bool m_wifiAvailable = false;
    bool m_wifiEnabled = false;
    bool m_networkConnected = false;

    QString m_networkType =
        QStringLiteral("Disconnected");

    QString m_ssid;

    QProcess *m_networkMonitor = nullptr;

    void updateStatus();
    void startNetworkMonitor();
};

#endif // NETWORKCONTROL_H