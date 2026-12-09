#ifndef POWERCONTROL_H
#define POWERCONTROL_H

#include <QObject>
#include <QTimer>

// Alimentation et batterie.
//
// Les actions (verrouiller, veille, éteindre, redémarrer) passent par
// D-Bus : logind pour l'alimentation, org.freedesktop.ScreenSaver pour
// le verrouillage. Chaque action n'est proposée (can*) que si le
// système l'autorise : sans service de verrouillage, canLock est faux.
class PowerControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool batteryAvailable READ batteryAvailable NOTIFY batteryChanged)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY batteryChanged)
    Q_PROPERTY(bool batteryCharging READ batteryCharging NOTIFY batteryChanged)
    // Minutes avant la décharge (ou la charge complète) au rythme actuel ;
    // -1 si la batterie ne le dit pas
    Q_PROPERTY(int batteryMinutes READ batteryMinutes NOTIFY batteryChanged)

    Q_PROPERTY(bool canLock READ canLock NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canSuspend READ canSuspend NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canHibernate READ canHibernate NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canPowerOff READ canPowerOff NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canReboot READ canReboot NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool powerManagementAvailable READ powerManagementAvailable NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool sessionEnding READ sessionEnding NOTIFY sessionEndingChanged)

public:
    explicit PowerControl(QObject *parent = nullptr);

    void lockOnLidClose();
    void setManagedSession(bool managed);

    bool batteryAvailable() const;
    int batteryPercent() const;
    bool batteryCharging() const;
    int batteryMinutes() const { return m_batteryMinutes; }

    // Temps restant d'après l'énergie (ou la charge) restante, celle de
    // la batterie pleine et la puissance (ou le courant) du moment, dans
    // la même unité ; -1 si le rythme est nul ou inconnu
    static int minutesRemaining(double now, double full, double rate, bool charging);

    bool canLock() const;
    bool canSuspend() const;
    bool canHibernate() const;
    bool canPowerOff() const;
    bool canReboot() const;
    bool powerManagementAvailable() const;
    bool sessionEnding() const;

    Q_INVOKABLE void lock();
    Q_INVOKABLE void suspend();
    Q_INVOKABLE void hibernate();
    Q_INVOKABLE void logout();
    Q_INVOKABLE void powerOff();
    Q_INVOKABLE void reboot();

    // Relit les capacités (service de verrouillage apparu, etc.).
    // Asynchrone : capabilitiesChanged est émis quand les réponses
    // de D-Bus arrivent.
    Q_INVOKABLE void refreshCapabilities();

signals:
    void batteryChanged();
    void capabilitiesChanged();
    void sessionEndingChanged();
    void actionFailed(const QString &message);

private slots:
    void onLogindPropertiesChanged(const QString &interface, const QVariantMap &properties);

private:
    void updateBattery();
    void logindCall(const QString &method, bool ending = false);
    void endSession(const QString &method);
    void setSessionEnding(bool ending);
    void reportActionFailure(const QString &message);

    // Ignore les réponses d'une relecture dépassée
    quint64 m_capabilitiesGeneration = 0;

    bool m_batteryAvailable = false;
    int m_batteryPercent = -1;
    bool m_batteryCharging = false;
    int m_batteryMinutes = -1;

    bool m_canLock = false;
    bool m_canSuspend = false;
    bool m_canHibernate = false;
    bool m_canPowerOff = false;
    bool m_canReboot = false;
    bool m_powerManagementAvailable = false;
    bool m_managedSession = false;
    bool m_sessionEnding = false;

    QTimer m_batteryTimer;
};

#endif // POWERCONTROL_H
