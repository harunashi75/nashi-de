#ifndef POWERCONTROL_H
#define POWERCONTROL_H

#include <QObject>

class PowerControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        bool batteryAvailable
        READ batteryAvailable
        NOTIFY batteryAvailableChanged
    )

public:
    explicit PowerControl(QObject *parent = nullptr);

    bool batteryAvailable() const;

signals:
    void batteryAvailableChanged();

private:
    bool m_batteryAvailable = false;

    void updateBatteryAvailability();
};

#endif // POWERCONTROL_H