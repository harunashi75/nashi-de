#include "controllogic.h"

#include "collation.h"
#include <QDBusObjectPath>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>

// ============================================================
// pactl
// ============================================================

namespace Pactl
{
std::optional<int> parseVolume(const QByteArray &output)
{
    const QString text = QString::fromUtf8(output).trimmed();

    if (!text.startsWith(QLatin1String("Volume:")))
        return std::nullopt;

    // « front-left: 39321 /  60% / -13.31 dB » : le pourcentage suit
    // la valeur brute et une barre oblique. Seule la ligne « Volume: »
    // compte (pas « balance » ni « Base Volume »).
    const QString volumeLine = text.section(QLatin1Char('\n'), 0, 0);

    static const QRegularExpression regex(QStringLiteral("/\\s*(\\d+)%"));

    std::optional<int> loudest;

    // Canaux déséquilibrés : le plus fort, comme l'applet de Plasma
    QRegularExpressionMatchIterator it = regex.globalMatch(volumeLine);

    while (it.hasNext()) {
        const int percent = it.next().captured(1).toInt();

        if (!loudest || percent > *loudest)
            loudest = percent;
    }

    return loudest;
}

std::optional<bool> parseMute(const QByteArray &output)
{
    const QString text = QString::fromUtf8(output).trimmed();

    if (!text.startsWith(QLatin1String("Mute:")))
        return std::nullopt;

    const QString value = text.section(QLatin1Char(':'), 1).trimmed();

    if (value.compare(QLatin1String("yes"), Qt::CaseInsensitive) == 0)
        return true;

    if (value.compare(QLatin1String("no"), Qt::CaseInsensitive) == 0)
        return false;

    return std::nullopt;
}

bool isVolumeEvent(const QByteArray &output)
{
    // « Event 'change' on sink #56 » : volume ou sourdine d'une sortie.
    // « Event 'change' on server #-1 » : sortie par défaut changée.
    // Les clients, sources et flux (« sink-input ») n'y touchent pas.
    const QList<QByteArray> lines = output.split('\n');

    for (const QByteArray &line : lines) {
        if (line.contains(" on sink #") || line.contains(" on server"))
            return true;
    }

    return false;
}

QVariantList parseSinks(const QByteArray &json, const QString &defaultSink)
{
    QVariantList result;
    const QJsonArray sinks = QJsonDocument::fromJson(json).array();

    for (const QJsonValue &value : sinks) {
        const QJsonObject sink = value.toObject();
        const QString name = sink.value(QStringLiteral("name")).toString();

        if (name.isEmpty())
            continue;

        const QJsonObject properties = sink.value(QStringLiteral("properties")).toObject();
        const QString form = properties.value(QStringLiteral("device.form_factor")).toString();
        const QString icon = properties.value(QStringLiteral("device.icon_name")).toString();

        QString kind = QStringLiteral("other");

        if (form == QLatin1String("headphone") || form == QLatin1String("headset")
            || form == QLatin1String("hands-free") || icon.contains(QLatin1String("headset"))
            || icon.contains(QLatin1String("headphone")))
            kind = QStringLiteral("headphones");
        else if (name.contains(QLatin1String("hdmi")) || form == QLatin1String("hdmi"))
            kind = QStringLiteral("hdmi");
        else if (name.startsWith(QLatin1String("bluez_")))
            kind = QStringLiteral("bluetooth");
        else if (form == QLatin1String("speaker") || form == QLatin1String("internal"))
            kind = QStringLiteral("speaker");

        QString description = sink.value(QStringLiteral("description")).toString();

        if (description.isEmpty())
            description = name;

        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("description"), description },
            { QStringLiteral("kind"), kind },
            { QStringLiteral("active"), name == defaultSink },
        });
    }

    return result;
}
}

// ============================================================
// NetworkManager
// ============================================================

namespace NetworkLogic
{
Summary summarize(const QList<Device> &devices)
{
    Summary summary;

    for (const Device &device : devices) {
        const bool activated = device.state == DeviceStateActivated;

        if (device.type == DeviceTypeWifi) {
            summary.wifiAvailable = true;

            if (activated && !summary.wifiConnected) {
                summary.wifiConnected = true;
                summary.wifiActiveConnection =
                    device.activeConnection == QLatin1String("/")
                        ? QString()
                        : device.activeConnection;
            }
        }

        if (device.type == DeviceTypeEthernet && activated)
            summary.ethernetConnected = true;
    }

    // Ethernet est prioritaire pour l'état principal si les deux
    // sont connectés en même temps, quel que soit l'ordre des
    // interfaces.
    if (summary.ethernetConnected)
        summary.networkType = QStringLiteral("Wired");
    else if (summary.wifiConnected)
        summary.networkType = QStringLiteral("Wi-Fi");

    return summary;
}
}

// ============================================================
// BlueZ
// ============================================================

namespace BluezLogic
{
bool isTracked(const QString &iface)
{
    return iface == AdapterInterface
        || iface == DeviceInterface
        || iface == BatteryInterface;
}

void mergeInterfaces(
    Objects &objects,
    const QString &path,
    const Interfaces &interfaces
)
{
    for (auto it = interfaces.cbegin(); it != interfaces.cend(); ++it) {
        if (isTracked(it.key()))
            objects[path][it.key()] = it.value();
    }
}

bool removeInterfaces(
    Objects &objects,
    const QString &path,
    const QStringList &interfaces
)
{
    auto object = objects.find(path);

    if (object == objects.end())
        return false;

    bool changed = false;

    for (const QString &iface : interfaces)
        changed = object->remove(iface) > 0 || changed;

    if (object->isEmpty())
        objects.erase(object);

    return changed;
}

bool applyPropertiesChanged(
    Objects &objects,
    const QString &path,
    const QString &iface,
    const QVariantMap &changed,
    const QStringList &invalidated
)
{
    auto object = objects.find(path);

    if (object == objects.end())
        return false;

    auto props = object->find(iface);

    if (props == object->end())
        return false;

    for (auto it = changed.cbegin(); it != changed.cend(); ++it)
        props->insert(it.key(), it.value());

    for (const QString &key : invalidated)
        props->remove(key);

    return true;
}

QString adapterPath(const Objects &objects)
{
    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        if (it->contains(AdapterInterface))
            return it.key();
    }

    return {};
}

namespace
{
// « Adapter » arrive de D-Bus comme QDBusObjectPath ; accepte aussi
// une chaîne.
QString adapterOf(const QVariantMap &device)
{
    const QVariant value = device.value(QStringLiteral("Adapter"));

    if (value.canConvert<QDBusObjectPath>())
        return value.value<QDBusObjectPath>().path();

    return value.toString();
}
}

QString devicePath(
    const Objects &objects,
    const QString &adapter,
    const QString &address
)
{
    if (adapter.isEmpty() || address.trimmed().isEmpty())
        return {};

    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        const QVariantMap device = it->value(DeviceInterface);

        if (device.isEmpty() || adapterOf(device) != adapter)
            continue;

        if (
            device.value(QStringLiteral("Address")).toString()
                .compare(address.trimmed(), Qt::CaseInsensitive) == 0
        ) {
            return it.key();
        }
    }

    return {};
}

QVariantList devices(const Objects &objects, const QString &adapter)
{
    QVariantList result;

    if (adapter.isEmpty())
        return result;

    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        const QVariantMap device = it->value(DeviceInterface);

        if (device.isEmpty() || adapterOf(device) != adapter)
            continue;

        const QString address =
            device.value(QStringLiteral("Address")).toString();

        QString name = device.value(QStringLiteral("Alias")).toString();

        if (name.isEmpty())
            name = device.value(QStringLiteral("Name")).toString();

        if (name.isEmpty())
            name = address;

        const QVariantMap battery = it->value(BatteryInterface);

        result.append(QVariantMap {
            { QStringLiteral("address"), address },
            { QStringLiteral("name"), name },
            { QStringLiteral("icon"),
              device.value(QStringLiteral("Icon")).toString() },
            { QStringLiteral("paired"),
              device.value(QStringLiteral("Paired")).toBool() },
            { QStringLiteral("trusted"),
              device.value(QStringLiteral("Trusted")).toBool() },
            { QStringLiteral("connected"),
              device.value(QStringLiteral("Connected")).toBool() },
            { QStringLiteral("battery"),
              battery.contains(QStringLiteral("Percentage"))
                  ? battery.value(QStringLiteral("Percentage")).toInt()
                  : -1 },
        });
    }

    // Ordre stable : la liste ne saute pas quand un appareil se
    // connecte pendant qu'on clique dessus.
    QCollator collator = Nashi::collator();

    std::stable_sort(
        result.begin(),
        result.end(),
        [&collator](const QVariant &a, const QVariant &b)
        {
            return collator.compare(
                a.toMap().value(QStringLiteral("name")).toString(),
                b.toMap().value(QStringLiteral("name")).toString()
            ) < 0;
        }
    );

    return result;
}
}

// ============================================================
// Rétroéclairage
// ============================================================

namespace BacklightLogic
{
namespace
{
QString readSysfs(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return {};

    return QString::fromUtf8(file.readAll()).trimmed();
}

int typeRank(const QString &type)
{
    if (type == QLatin1String("firmware"))
        return 0;

    if (type == QLatin1String("platform"))
        return 1;

    if (type == QLatin1String("raw"))
        return 2;

    return 3;
}
}

int toPercent(int value, int maxBrightness)
{
    if (maxBrightness <= 0)
        return 0;

    return qBound(
        0,
        int(std::lround(value * 100.0 / maxBrightness)),
        100
    );
}

uint toRaw(int percent, int maxBrightness)
{
    if (maxBrightness <= 0)
        return 0;

    return uint(std::lround(
        qBound(0, percent, 100) * double(maxBrightness) / 100.0
    ));
}

std::optional<Backlight> detect(const QString &sysfsDir)
{
    const QDir dir(sysfsDir);

    // Les entrées de /sys/class/backlight sont des liens symboliques
    const QStringList entries =
        dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    std::optional<Backlight> best;
    int bestRank = 99;

    for (const QString &entry : entries) {
        const QString base = dir.filePath(entry);

        bool ok = false;
        const int max =
            readSysfs(base + QStringLiteral("/max_brightness")).toInt(&ok);

        if (!ok || max <= 0)
            continue;

        const int rank = typeRank(readSysfs(base + QStringLiteral("/type")));

        if (rank >= bestRank)
            continue;

        Backlight backlight;
        backlight.device = entry;
        backlight.maxBrightness = max;

        // actual_brightness reflète le matériel ; brightness la
        // dernière consigne. On préfère la première.
        int current =
            readSysfs(base + QStringLiteral("/actual_brightness")).toInt(&ok);

        if (!ok)
            current = readSysfs(base + QStringLiteral("/brightness")).toInt(&ok);

        if (ok)
            backlight.percent = toPercent(current, max);

        best = backlight;
        bestRank = rank;
    }

    return best;
}
}

// ============================================================
// logind
// ============================================================

namespace LogindLogic
{
bool allows(const QString &answer)
{
    return answer == QLatin1String("yes")
        || answer == QLatin1String("challenge");
}
}
