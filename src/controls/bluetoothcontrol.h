#ifndef BLUETOOTHCONTROL_H
#define BLUETOOTHCONTROL_H

#include <QObject>
#include <QProcess>
#include <QString>
#include <QVariantList>

class BluetoothControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        bool bluetoothAvailable
        READ bluetoothAvailable
        NOTIFY bluetoothAvailableChanged
    )

    Q_PROPERTY(
        bool bluetoothEnabled
        READ bluetoothEnabled
        NOTIFY bluetoothEnabledChanged
    )

    Q_PROPERTY(
        QString bluetoothControllerName
        READ bluetoothControllerName
        NOTIFY bluetoothControllerNameChanged
    )

    Q_PROPERTY(
        QVariantList bluetoothDevices
        READ bluetoothDevices
        NOTIFY bluetoothDevicesChanged
    )

public:
    explicit BluetoothControl(QObject *parent = nullptr);
    ~BluetoothControl() override;

    bool bluetoothAvailable() const;
    bool bluetoothEnabled() const;

    QString bluetoothControllerName() const;
    QVariantList bluetoothDevices() const;

    Q_INVOKABLE void setBluetoothEnabled(bool enabled);
    Q_INVOKABLE void toggleBluetooth();

    Q_INVOKABLE void connectBluetoothDevice(
        const QString &address
    );

    Q_INVOKABLE void disconnectBluetoothDevice(
        const QString &address
    );

signals:
    void bluetoothAvailableChanged();
    void bluetoothEnabledChanged();
    void bluetoothControllerNameChanged();
    void bluetoothDevicesChanged();

private:
    bool m_bluetoothAvailable = false;
    bool m_bluetoothEnabled = false;

    QString m_bluetoothControllerName;
    QVariantList m_bluetoothDevices;

    QProcess *m_bluetoothMonitor = nullptr;

    void updateBluetoothStatus();
    void updateBluetoothDevices();
    void startBluetoothMonitor();
};

#endif // BLUETOOTHCONTROL_H