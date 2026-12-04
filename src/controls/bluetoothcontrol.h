#ifndef BLUETOOTHCONTROL_H
#define BLUETOOTHCONTROL_H

#include "controls/controllogic.h"

#include <QDBusMessage>
#include <QObject>
#include <QString>
#include <QVariantList>

#include <functional>

class QDBusServiceWatcher;
class BluetoothAgent;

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

    // Recherche de nouveaux appareils en cours (Adapter1.Discovering)
    Q_PROPERTY(
        bool discovering
        READ discovering
        NOTIFY discoveringChanged
    )

    Q_PROPERTY(
        QVariantList bluetoothDevices
        READ bluetoothDevices
        NOTIFY bluetoothDevicesChanged
    )
    Q_PROPERTY(QVariantMap pairingPrompt READ pairingPrompt NOTIFY pairingPromptChanged)

public:
    explicit BluetoothControl(QObject *parent = nullptr);

    bool bluetoothAvailable() const;
    bool bluetoothEnabled() const;

    QString bluetoothControllerName() const;
    QVariantList bluetoothDevices() const;
    bool discovering() const;
    QVariantMap pairingPrompt() const;

    Q_INVOKABLE void setBluetoothEnabled(bool enabled);
    Q_INVOKABLE void toggleBluetooth();

    Q_INVOKABLE void connectBluetoothDevice(
        const QString &address
    );

    Q_INVOKABLE void disconnectBluetoothDevice(
        const QString &address
    );

    // Recherche des appareils à proximité (ils apparaissent dans
    // bluetoothDevices avec paired = false)
    Q_INVOKABLE void startDiscovery();
    Q_INVOKABLE void stopDiscovery();

    // Appaire, marque comme fiable puis connecte
    Q_INVOKABLE void pairDevice(const QString &address);
    Q_INVOKABLE void answerPairing(const QString &code);
    Q_INVOKABLE void cancelPairing();

    // Oublie l'appareil (il faudra l'appairer à nouveau)
    Q_INVOKABLE void removeDevice(const QString &address);

signals:
    void bluetoothAvailableChanged();
    void bluetoothEnabledChanged();
    void bluetoothControllerNameChanged();
    void bluetoothDevicesChanged();
    void discoveringChanged();
    void pairingPromptChanged();
    void pairingFinished();

    // Échec d'une action demandée (message lisible, en français)
    void errorOccurred(const QString &message);

private slots:
    void onInterfacesAdded(const QDBusMessage &message);
    void onInterfacesRemoved(const QDBusMessage &message);
    void onPropertiesChanged(const QDBusMessage &message);

private:
    bool m_bluetoothAvailable = false;
    bool m_bluetoothEnabled = false;

    QString m_bluetoothControllerName;
    QVariantList m_bluetoothDevices;
    bool m_discovering = false;

    // Chemin D-Bus -> interfaces (Adapter1, Device1, Battery1)
    BluezLogic::Objects m_objects;

    QDBusServiceWatcher *m_serviceWatcher = nullptr;
    BluetoothAgent *m_agent = nullptr;

    void loadObjects();

    void callDevice(
        const QString &address,
        const QString &method,
        std::function<void()> onSuccess = {}
    );

    void setDeviceTrusted(const QString &path);
    void callAdapter(const QString &method, const QString &what);

    void publish();
};

#endif // BLUETOOTHCONTROL_H
