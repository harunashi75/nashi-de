#ifndef CONTROLLOGIC_H
#define CONTROLLOGIC_H

// Logique pure des contrôles système : lecture des sorties de pactl,
// synthèse de l'état NetworkManager, liste des appareils BlueZ, choix
// du rétroéclairage. Aucune dépendance à D-Bus ni aux processus, pour
// pouvoir la tester avec des données figées (voir tests/).

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <optional>

namespace Pactl
{
// « Volume: front-left: 39321 /  60% / … » -> 60. Si les canaux
// diffèrent, le plus fort.
std::optional<int> parseVolume(const QByteArray &output);

// « Mute: yes » -> true, « Mute: no » -> false.
std::optional<bool> parseMute(const QByteArray &output);

// Vrai si une sortie de « pactl subscribe » peut changer le volume
// de la sortie par défaut (sink ou serveur).
bool isVolumeEvent(const QByteArray &output);

// Sortie de « pactl --format=json list sinks » -> liste de
// { name, description, kind, active } (QVariantMap), `kind` valant
// headphones, speaker, hdmi, bluetooth ou other. `active` : la sortie
// par défaut. Les entrées sans nom sont ignorées.
QVariantList parseSinks(const QByteArray &json, const QString &defaultSink);
}

namespace NetworkLogic
{
// NMDeviceType
constexpr uint DeviceTypeEthernet = 1;
constexpr uint DeviceTypeWifi = 2;

// NMDeviceState : NM_DEVICE_STATE_ACTIVATED (« connected » dans nmcli)
constexpr uint DeviceStateActivated = 100;

struct Device
{
    uint type = 0;
    uint state = 0;
    QString activeConnection;
};

struct Summary
{
    bool wifiAvailable = false;
    bool wifiConnected = false;
    bool ethernetConnected = false;

    // "Wired", "Wi-Fi" ou "Disconnected"
    QString networkType = QStringLiteral("Disconnected");

    // Connexion active de l'interface Wi-Fi (chemin D-Bus), vide si
    // aucune : son « Id » donne le nom affiché.
    QString wifiActiveConnection;

    bool connected() const { return wifiConnected || ethernetConnected; }
};

Summary summarize(const QList<Device> &devices);
}

namespace BluezLogic
{
inline const QString AdapterInterface = QStringLiteral("org.bluez.Adapter1");
inline const QString DeviceInterface = QStringLiteral("org.bluez.Device1");
inline const QString BatteryInterface = QStringLiteral("org.bluez.Battery1");

// Interfaces d'un objet : nom -> propriétés
using Interfaces = QMap<QString, QVariantMap>;

// Chemin D-Bus -> interfaces suivies
using Objects = QMap<QString, Interfaces>;

bool isTracked(const QString &iface);

// InterfacesAdded / GetManagedObjects : ne garde que les interfaces
// suivies.
void mergeInterfaces(Objects &objects, const QString &path, const Interfaces &interfaces);

// InterfacesRemoved. Vrai si quelque chose a changé.
bool removeInterfaces(Objects &objects, const QString &path, const QStringList &interfaces);

// PropertiesChanged. Vrai si l'objet et l'interface sont connus.
bool applyPropertiesChanged(
    Objects &objects,
    const QString &path,
    const QString &iface,
    const QVariantMap &changed,
    const QStringList &invalidated
);

// Premier contrôleur (hci0 avant hci1), vide s'il n'y en a pas.
QString adapterPath(const Objects &objects);

// Objet de l'appareil d'adresse `address` sur le contrôleur `adapter`.
QString devicePath(const Objects &objects, const QString &adapter, const QString &address);

// Appareils du contrôleur pour QML, triés par nom :
// { address, name, icon, paired, trusted, connected, battery }.
QVariantList devices(const Objects &objects, const QString &adapter);
}

namespace BacklightLogic
{
struct Backlight
{
    QString device;
    int maxBrightness = 0;
    int percent = -1;  // -1 si la valeur actuelle est illisible
};

// Choisit le rétroéclairage dans `sysfsDir` (/sys/class/backlight)
// avec la priorité de systemd-backlight : firmware, platform, raw.
std::optional<Backlight> detect(const QString &sysfsDir);

int toPercent(int value, int maxBrightness);
uint toRaw(int percent, int maxBrightness);
}

namespace LogindLogic
{
// Réponse de CanSuspend, CanPowerOff… : "yes" ou "challenge" = permis.
bool allows(const QString &answer);
}

#endif // CONTROLLOGIC_H
