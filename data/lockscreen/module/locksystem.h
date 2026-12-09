#ifndef LOCKSYSTEM_H
#define LOCKSYSTEM_H

#include <QDBusConnection>
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Alimentation (logind), Wi-Fi (NetworkManager) et journal d'activité du
// shell pour l'écran de verrouillage, que KScreenLocker charge sans accès au reste de Nashi.
// Module QML org.nashi.lock.
class LockSystem : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool canSuspend READ canSuspend NOTIFY powerChanged)
    Q_PROPERTY(bool canReboot READ canReboot NOTIFY powerChanged)
    Q_PROPERTY(bool canPowerOff READ canPowerOff NOTIFY powerChanged)
    // Une carte Wi-Fi est présente et NetworkManager répond
    Q_PROPERTY(bool wifiAvailable READ wifiAvailable NOTIFY wifiChanged)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled WRITE setWifiEnabled NOTIFY wifiChanged)

public:
    explicit LockSystem(QObject *parent = nullptr);

    bool canSuspend() const { return m_canSuspend; }
    bool canReboot() const { return m_canReboot; }
    bool canPowerOff() const { return m_canPowerOff; }
    bool wifiAvailable() const { return m_wifiAvailable; }
    bool wifiEnabled() const { return m_wifiEnabled; }
    void setWifiEnabled(bool enabled);

    Q_INVOKABLE void suspend();
    Q_INVOKABLE void reboot();
    Q_INVOKABLE void powerOff();
    Q_INVOKABLE void refreshWifi();
    // Ce que le shell a noté depuis `sinceMs` (millisecondes depuis
    // l'époque) : { notifications, apps, downloads } ; tout à zéro si le
    // journal est absent
    Q_INVOKABLE QVariantMap activitySince(double sinceMs) const;

signals:
    void powerChanged();
    void wifiChanged();

private:
    void ask(const QString &method, bool LockSystem::*answer);
    void act(const QString &method);

    QDBusConnection m_bus = QDBusConnection::systemBus();
    bool m_canSuspend = false;
    bool m_canReboot = false;
    bool m_canPowerOff = false;
    bool m_wifiAvailable = false;
    bool m_wifiEnabled = false;
};

#endif // LOCKSYSTEM_H
