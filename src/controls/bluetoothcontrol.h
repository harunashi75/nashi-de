#ifndef BLUETOOTHCONTROL_H
#define BLUETOOTHCONTROL_H

#include "controls/controllogic.h"

#include <QDBusMessage>
#include <QObject>
#include <QString>
#include <QVariantList>

class QDBusServiceWatcher;

// État Bluetooth lu directement sur D-Bus auprès de BlueZ
// (org.bluez sur le bus système). Une copie locale des objets BlueZ
// est tenue à jour par les signaux ObjectManager et PropertiesChanged :
// aucune commande externe, aucun appel bloquant.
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

private slots:
    void onInterfacesAdded(const QDBusMessage &message);
    void onInterfacesRemoved(const QDBusMessage &message);
    void onPropertiesChanged(const QDBusMessage &message);

private:
    bool m_bluetoothAvailable = false;
    bool m_bluetoothEnabled = false;

    QString m_bluetoothControllerName;
    QVariantList m_bluetoothDevices;

    // Chemin D-Bus -> interfaces (Adapter1, Device1, Battery1)
    BluezLogic::Objects m_objects;

    QDBusServiceWatcher *m_serviceWatcher = nullptr;

    void loadObjects();

    void callDevice(
        const QString &address,
        const QString &method
    );

    void publish();
};

#endif // BLUETOOTHCONTROL_H
