// Tests de la logique des contrôles système (src/controls/controllogic).
//
// Données figées : sorties de pactl dans tests/data/pactl (relevées sur
// une vraie machine ou au format exact de pactl), objets BlueZ et
// interfaces NetworkManager reproduits tels que D-Bus les livre, faux
// /sys/class/backlight dans un dossier temporaire.

#include "controls/controllogic.h"
#include "controls/powercontrol.h"

#include <QDBusObjectPath>
#include <QFile>
#include <QLocale>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

using namespace NetworkLogic;
using namespace BluezLogic;

namespace
{
QByteArray fixture(const QString &name)
{
    QFile file(QStringLiteral(NASHI_TEST_DATA_DIR "/") + name);

    if (!file.open(QIODevice::ReadOnly))
        qFatal("fixture introuvable : %s", qPrintable(file.fileName()));

    return file.readAll();
}

// Propriétés Device1 telles que BlueZ les envoie (Adapter est un
// chemin d'objet D-Bus).
QVariantMap bluezDevice(
    const QString &adapter,
    const QString &address,
    const QString &alias,
    bool connected = false
)
{
    QVariantMap props {
        { QStringLiteral("Address"), address },
        { QStringLiteral("Adapter"),
          QVariant::fromValue(QDBusObjectPath(adapter)) },
        { QStringLiteral("Paired"), true },
        { QStringLiteral("Trusted"), true },
        { QStringLiteral("Connected"), connected },
        { QStringLiteral("Icon"), QStringLiteral("audio-headset") },
    };

    if (!alias.isEmpty()) {
        props.insert(QStringLiteral("Alias"), alias);
        props.insert(QStringLiteral("Name"), alias);
    }

    return props;
}

QVariantMap bluezAdapter(const QString &alias, bool powered)
{
    return {
        { QStringLiteral("Address"), QStringLiteral("E8:9C:25:5D:BB:8D") },
        { QStringLiteral("Alias"), alias },
        { QStringLiteral("Powered"), powered },
    };
}

// Instantané réel de cette machine : un contrôleur, un casque appairé.
Objects realBluezSnapshot()
{
    Objects objects;

    mergeInterfaces(objects, QStringLiteral("/org/bluez"), {
        // Interfaces non suivies : doivent être ignorées
        { QStringLiteral("org.bluez.AgentManager1"), {} },
        { QStringLiteral("org.bluez.ProfileManager1"), {} },
    });

    mergeInterfaces(objects, QStringLiteral("/org/bluez/hci0"), {
        { AdapterInterface,
          bluezAdapter(QStringLiteral("haru-systemproductname"), true) },
        { QStringLiteral("org.bluez.GattManager1"), {} },
        { QStringLiteral("org.bluez.Media1"), {} },
    });

    mergeInterfaces(objects, QStringLiteral("/org/bluez/hci0/dev_44_73_D6_F8_CC_53"), {
        { DeviceInterface,
          bluezDevice(QStringLiteral("/org/bluez/hci0"),
                      QStringLiteral("44:73:D6:F8:CC:53"),
                      QStringLiteral("Zone Vibe 100")) },
        { QStringLiteral("org.bluez.MediaControl1"), {} },
    });

    return objects;
}

QStringList names(const QVariantList &devices)
{
    QStringList result;

    for (const QVariant &device : devices)
        result << device.toMap().value(QStringLiteral("name")).toString();

    return result;
}

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

// Fausse entrée de /sys/class/backlight. Valeur vide = fichier absent.
void addBacklight(
    const QTemporaryDir &sysfs,
    const QString &name,
    const QByteArray &type,
    const QByteArray &max,
    const QByteArray &actual,
    const QByteArray &brightness = {}
)
{
    QDir dir(sysfs.path());
    QVERIFY(dir.mkpath(name));

    const QString base = dir.filePath(name) + QLatin1Char('/');

    if (!type.isEmpty())
        writeFile(base + QStringLiteral("type"), type + '\n');
    if (!max.isEmpty())
        writeFile(base + QStringLiteral("max_brightness"), max + '\n');
    if (!actual.isEmpty())
        writeFile(base + QStringLiteral("actual_brightness"), actual + '\n');
    if (!brightness.isEmpty())
        writeFile(base + QStringLiteral("brightness"), brightness + '\n');
}
}

class TestControlLogic : public QObject
{
    Q_OBJECT

private slots:
    // ---------------------------------------------------------- pactl

    void pactlVolume_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<int>("expected");  // -1 : pas de valeur

        QTest::newRow("stéréo (relevé réel)") << "volume-stereo.txt" << 60;
        QTest::newRow("mono") << "volume-mono.txt" << 65;
        QTest::newRow("5.1") << "volume-5.1.txt" << 70;
        QTest::newRow("au-delà de 100 %") << "volume-over-100.txt" << 150;
        QTest::newRow("muet à 0 %") << "volume-zero.txt" << 0;
        QTest::newRow("canaux déséquilibrés : le plus fort")
            << "volume-unbalanced.txt" << 80;
        QTest::newRow("sortie absente (relevé réel)")
            << "volume-no-sink.txt" << -1;
    }

    void pactlVolume()
    {
        QFETCH(QString, file);
        QFETCH(int, expected);

        const std::optional<int> volume = Pactl::parseVolume(fixture(file));

        if (expected < 0)
            QVERIFY(!volume.has_value());
        else
            QCOMPARE(volume, std::optional<int>(expected));
    }

    void pactlVolumeRejectsGarbage()
    {
        QVERIFY(!Pactl::parseVolume({}).has_value());
        QVERIFY(!Pactl::parseVolume("Mute: no\n").has_value());
        QVERIFY(!Pactl::parseVolume("Volume: n/a\n").has_value());
        // « Base Volume » d'un pactl list : pas une réponse de get-sink-volume
        QVERIFY(!Pactl::parseVolume("Base Volume: 65536 / 100% / 0.00 dB\n").has_value());
    }

    void pactlMute_data()
    {
        QTest::addColumn<QByteArray>("output");
        QTest::addColumn<int>("expected");  // -1 : pas de valeur

        QTest::newRow("non (relevé réel)") << fixture("mute-no.txt") << 0;
        QTest::newRow("oui") << fixture("mute-yes.txt") << 1;
        QTest::newRow("vide") << QByteArray() << -1;
        QTest::newRow("erreur")
            << QByteArray("Failed to get sink information: No such entity\n") << -1;
        // L'ancien analyseur acceptait n'importe quel texte finissant par « yes »
        QTest::newRow("texte finissant par yes") << QByteArray("Volume: yes\n") << -1;
        QTest::newRow("valeur inconnue") << QByteArray("Mute: maybe\n") << -1;
    }

    void pactlMute()
    {
        QFETCH(QByteArray, output);
        QFETCH(int, expected);

        const std::optional<bool> muted = Pactl::parseMute(output);

        if (expected < 0)
            QVERIFY(!muted.has_value());
        else
            QCOMPARE(muted, std::optional<bool>(expected == 1));
    }

    void pactlSubscribe_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("relevant");

        QTest::newRow("clients (relevé réel)") << "subscribe-clients.txt" << false;
        QTest::newRow("changement d'une sortie") << "subscribe-sink.txt" << true;
        QTest::newRow("sortie par défaut changée") << "subscribe-server.txt" << true;
        QTest::newRow("flux, sources, cartes") << "subscribe-streams.txt" << false;
    }

    void pactlSubscribe()
    {
        QFETCH(QString, file);
        QFETCH(bool, relevant);

        QCOMPARE(Pactl::isVolumeEvent(fixture(file)), relevant);
    }

    void pactlSinks()
    {
        const QVariantList sinks = Pactl::parseSinks(
            fixture(QStringLiteral("sinks.json")),
            QStringLiteral("bluez_output.AA_BB_CC_DD_EE_FF.1"));

        // L'entrée sans nom est ignorée
        QCOMPARE(sinks.size(), 4);
        QCOMPARE(sinks.at(0).toMap().value("kind").toString(), QStringLiteral("hdmi"));
        QCOMPARE(sinks.at(1).toMap().value("kind").toString(), QStringLiteral("speaker"));
        QCOMPARE(sinks.at(2).toMap().value("kind").toString(), QStringLiteral("headphones"));
        QCOMPARE(sinks.at(3).toMap().value("kind").toString(), QStringLiteral("bluetooth"));
        QCOMPARE(sinks.at(2).toMap().value("description").toString(), QStringLiteral("WH-1000XM4"));

        int active = 0;
        for (const QVariant &sink : sinks)
            active += sink.toMap().value("active").toBool();
        QCOMPARE(active, 1);
        QVERIFY(sinks.at(2).toMap().value("active").toBool());

        QVERIFY(Pactl::parseSinks({}, {}).isEmpty());
        QVERIFY(Pactl::parseSinks("pas du json", {}).isEmpty());
    }

    // ------------------------------------------------- NetworkManager

    void networkRealMachine()
    {
        // Relevé réel : lo (loopback), eno1 (Ethernet), tailscale0 (tun),
        // tous activés.
        const Summary summary = summarize({
            { 32, DeviceStateActivated, "/org/freedesktop/NetworkManager/ActiveConnection/1" },
            { DeviceTypeEthernet, DeviceStateActivated, "/org/freedesktop/NetworkManager/ActiveConnection/9" },
            { 16, DeviceStateActivated, "/org/freedesktop/NetworkManager/ActiveConnection/2" },
        });

        QVERIFY(summary.ethernetConnected);
        QVERIFY(!summary.wifiAvailable);
        QVERIFY(!summary.wifiConnected);
        QVERIFY(summary.connected());
        QCOMPARE(summary.networkType, QStringLiteral("Wired"));
        QVERIFY(summary.wifiActiveConnection.isEmpty());
    }

    void networkWifiOnly()
    {
        const Summary summary = summarize({
            { 32, DeviceStateActivated, "/org/freedesktop/NetworkManager/ActiveConnection/1" },
            { DeviceTypeWifi, DeviceStateActivated, "/org/freedesktop/NetworkManager/ActiveConnection/4" },
        });

        QVERIFY(summary.wifiAvailable);
        QVERIFY(summary.wifiConnected);
        QCOMPARE(summary.networkType, QStringLiteral("Wi-Fi"));
        QCOMPARE(summary.wifiActiveConnection,
                 QStringLiteral("/org/freedesktop/NetworkManager/ActiveConnection/4"));
    }

    void networkEthernetWinsInAnyOrder_data()
    {
        QTest::addColumn<bool>("wifiFirst");

        QTest::newRow("Wi-Fi puis Ethernet") << true;
        QTest::newRow("Ethernet puis Wi-Fi") << false;
    }

    void networkEthernetWinsInAnyOrder()
    {
        // L'ancien code laissait gagner la dernière interface lue
        QFETCH(bool, wifiFirst);

        const Device wifi { DeviceTypeWifi, DeviceStateActivated, "/ac/4" };
        const Device ethernet { DeviceTypeEthernet, DeviceStateActivated, "/ac/9" };

        const Summary summary = summarize(
            wifiFirst ? QList<Device> { wifi, ethernet }
                      : QList<Device> { ethernet, wifi }
        );

        QCOMPARE(summary.networkType, QStringLiteral("Wired"));
        QVERIFY(summary.wifiConnected);
        // Le nom du Wi-Fi reste connu même si Ethernet l'emporte
        QCOMPARE(summary.wifiActiveConnection, QStringLiteral("/ac/4"));
    }

    void networkWifiPresentButDisconnected()
    {
        // NM_DEVICE_STATE_DISCONNECTED = 30, UNAVAILABLE = 20 (radio coupée)
        for (const uint state : { 20u, 30u }) {
            const Summary summary = summarize({ { DeviceTypeWifi, state, "/" } });

            QVERIFY(summary.wifiAvailable);
            QVERIFY(!summary.connected());
            QCOMPARE(summary.networkType, QStringLiteral("Disconnected"));
        }
    }

    void networkActivatingIsNotConnected()
    {
        // NM_DEVICE_STATE_IP_CONFIG = 70 : pas encore connecté
        const Summary summary = summarize({ { DeviceTypeEthernet, 70, "/ac/9" } });

        QVERIFY(!summary.connected());
    }

    void networkActiveConnectionNone()
    {
        // « / » est le chemin nul de D-Bus : pas de nom à demander
        const Summary summary = summarize({ { DeviceTypeWifi, DeviceStateActivated, "/" } });

        QVERIFY(summary.wifiConnected);
        QVERIFY(summary.wifiActiveConnection.isEmpty());
    }

    void networkFirstActivatedWifiWins()
    {
        const Summary summary = summarize({
            { DeviceTypeWifi, 30, "/" },
            { DeviceTypeWifi, DeviceStateActivated, "/ac/5" },
            { DeviceTypeWifi, DeviceStateActivated, "/ac/6" },
        });

        QCOMPARE(summary.wifiActiveConnection, QStringLiteral("/ac/5"));
    }

    void networkNoDevices()
    {
        // Une interface illisible reste « inconnue » (type 0)
        for (const QList<Device> &devices : { QList<Device> {}, QList<Device> { Device {} } }) {
            const Summary summary = summarize(devices);

            QVERIFY(!summary.wifiAvailable);
            QVERIFY(!summary.connected());
            QCOMPARE(summary.networkType, QStringLiteral("Disconnected"));
        }
    }

    // ---------------------------------------------------------- BlueZ

    void bluezRealSnapshot()
    {
        const Objects objects = realBluezSnapshot();

        // Les interfaces non suivies ne sont pas gardées
        QVERIFY(!objects.contains(QStringLiteral("/org/bluez")));
        QCOMPARE(objects.value(QStringLiteral("/org/bluez/hci0")).keys(),
                 QStringList { AdapterInterface });

        const QString adapter = adapterPath(objects);
        QCOMPARE(adapter, QStringLiteral("/org/bluez/hci0"));

        const QVariantList list = devices(objects, adapter);
        QCOMPARE(list.size(), 1);

        const QVariantMap device = list.first().toMap();
        QCOMPARE(device.value("address").toString(), QStringLiteral("44:73:D6:F8:CC:53"));
        QCOMPARE(device.value("name").toString(), QStringLiteral("Zone Vibe 100"));
        QCOMPARE(device.value("icon").toString(), QStringLiteral("audio-headset"));
        QCOMPARE(device.value("paired").toBool(), true);
        QCOMPARE(device.value("trusted").toBool(), true);
        QCOMPARE(device.value("connected").toBool(), false);
        QCOMPARE(device.value("battery").toInt(), -1);

        // Exactement les clés lues par ui/quicksettings/BluetoothDevices.qml
        QCOMPARE(device.keys(), (QStringList {
            "address", "battery", "connected", "icon", "name", "paired", "trusted" }));
    }

    void bluezNoAdapter()
    {
        Objects objects;

        mergeInterfaces(objects, QStringLiteral("/org/bluez/hci0/dev_X"), {
            { DeviceInterface, bluezDevice("/org/bluez/hci0", "AA:BB:CC:DD:EE:FF", "Orphelin") },
        });

        QVERIFY(adapterPath(objects).isEmpty());
        QVERIFY(devices(objects, adapterPath(objects)).isEmpty());
        QVERIFY(devicePath(objects, adapterPath(objects), "AA:BB:CC:DD:EE:FF").isEmpty());
    }

    void bluezFirstAdapterOnly()
    {
        Objects objects;

        mergeInterfaces(objects, "/org/bluez/hci1", { { AdapterInterface, bluezAdapter("USB", true) } });
        mergeInterfaces(objects, "/org/bluez/hci0", { { AdapterInterface, bluezAdapter("Intégré", true) } });
        mergeInterfaces(objects, "/org/bluez/hci0/dev_A", {
            { DeviceInterface, bluezDevice("/org/bluez/hci0", "00:00:00:00:00:0A", "Sur hci0") } });
        mergeInterfaces(objects, "/org/bluez/hci1/dev_B", {
            { DeviceInterface, bluezDevice("/org/bluez/hci1", "00:00:00:00:00:0B", "Sur hci1") } });

        QCOMPARE(adapterPath(objects), QStringLiteral("/org/bluez/hci0"));
        QCOMPARE(names(devices(objects, "/org/bluez/hci0")), QStringList { "Sur hci0" });

        // Un appareil d'un autre contrôleur n'est pas joignable par adresse
        QVERIFY(devicePath(objects, "/org/bluez/hci0", "00:00:00:00:00:0B").isEmpty());
    }

    void bluezNameFallbacks()
    {
        Objects objects;
        mergeInterfaces(objects, "/org/bluez/hci0", { { AdapterInterface, bluezAdapter("PC", true) } });

        QVariantMap nameOnly = bluezDevice("/org/bluez/hci0", "00:00:00:00:00:01", {});
        nameOnly.insert("Name", QStringLiteral("Nom seul"));

        mergeInterfaces(objects, "/org/bluez/hci0/dev_1", { { DeviceInterface, nameOnly } });
        mergeInterfaces(objects, "/org/bluez/hci0/dev_2", {
            { DeviceInterface, bluezDevice("/org/bluez/hci0", "00:00:00:00:00:02", {}) } });

        QCOMPARE(names(devices(objects, "/org/bluez/hci0")),
                 (QStringList { "00:00:00:00:00:02", "Nom seul" }));
    }

    void bluezBattery()
    {
        Objects objects = realBluezSnapshot();
        const QString path = "/org/bluez/hci0/dev_44_73_D6_F8_CC_53";

        // Percentage est un octet (y) sur D-Bus
        mergeInterfaces(objects, path, {
            { BatteryInterface, { { "Percentage", QVariant::fromValue<uchar>(87) } } } });

        QCOMPARE(devices(objects, "/org/bluez/hci0").first().toMap().value("battery").toInt(), 87);

        QVERIFY(removeInterfaces(objects, path, { BatteryInterface }));
        QCOMPARE(devices(objects, "/org/bluez/hci0").first().toMap().value("battery").toInt(), -1);
    }

    void bluezSortedByName()
    {
        // Le tri suit la langue du bureau. Avec la locale « C » (celle
        // de ctest), Qt ignore le tri numérique : on fixe donc une
        // vraie locale pour ce test.
        const QLocale previous;
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        const auto restore = qScopeGuard([previous]() { QLocale::setDefault(previous); });

        Objects objects;
        mergeInterfaces(objects, "/org/bluez/hci0", { { AdapterInterface, bluezAdapter("PC", true) } });

        const QStringList aliases { "souris", "Speaker 10", "Clavier", "Speaker 2" };

        for (int i = 0; i < aliases.size(); ++i) {
            mergeInterfaces(objects, QStringLiteral("/org/bluez/hci0/dev_%1").arg(i), {
                { DeviceInterface,
                  bluezDevice("/org/bluez/hci0", QStringLiteral("00:00:00:00:00:%1").arg(i), aliases.at(i)) } });
        }

        // Sans tenir compte de la casse, et « 2 » avant « 10 »
        QCOMPARE(names(devices(objects, "/org/bluez/hci0")),
                 (QStringList { "Clavier", "souris", "Speaker 2", "Speaker 10" }));
    }

    void bluezPropertiesChanged()
    {
        Objects objects = realBluezSnapshot();
        const QString path = "/org/bluez/hci0/dev_44_73_D6_F8_CC_53";

        QVERIFY(applyPropertiesChanged(objects, path, DeviceInterface,
                                       { { "Connected", true }, { "RSSI", -52 } }, {}));
        QCOMPARE(devices(objects, "/org/bluez/hci0").first().toMap().value("connected").toBool(), true);

        // Propriété invalidée : retirée
        QVERIFY(applyPropertiesChanged(objects, path, DeviceInterface, {}, { "Alias" }));
        QCOMPARE(names(devices(objects, "/org/bluez/hci0")), QStringList { "Zone Vibe 100" });  // repli sur Name

        // Contrôleur éteint
        QVERIFY(applyPropertiesChanged(objects, "/org/bluez/hci0", AdapterInterface,
                                       { { "Powered", false } }, {}));
        QCOMPARE(objects.value("/org/bluez/hci0").value(AdapterInterface).value("Powered").toBool(), false);

        // Objet ou interface inconnus : ignorés
        QVERIFY(!applyPropertiesChanged(objects, "/org/bluez/hci0/dev_inconnu", DeviceInterface,
                                        { { "Connected", true } }, {}));
        QVERIFY(!applyPropertiesChanged(objects, path, "org.bluez.MediaControl1",
                                        { { "Connected", true } }, {}));
    }

    void bluezDeviceRemoved()
    {
        Objects objects = realBluezSnapshot();
        const QString path = "/org/bluez/hci0/dev_44_73_D6_F8_CC_53";

        QVERIFY(removeInterfaces(objects, path, { DeviceInterface, "org.bluez.MediaControl1" }));
        QVERIFY(!objects.contains(path));
        QVERIFY(devices(objects, "/org/bluez/hci0").isEmpty());

        // Déjà retiré, ou jamais vu
        QVERIFY(!removeInterfaces(objects, path, { DeviceInterface }));
    }

    void bluezDevicePathByAddress()
    {
        const Objects objects = realBluezSnapshot();
        const QString expected = "/org/bluez/hci0/dev_44_73_D6_F8_CC_53";

        QCOMPARE(devicePath(objects, "/org/bluez/hci0", "44:73:D6:F8:CC:53"), expected);
        QCOMPARE(devicePath(objects, "/org/bluez/hci0", " 44:73:d6:f8:cc:53 "), expected);
        QVERIFY(devicePath(objects, "/org/bluez/hci0", "").isEmpty());
        QVERIFY(devicePath(objects, "/org/bluez/hci0", "00:11:22:33:44:55").isEmpty());
    }

    // -------------------------------------------------- rétroéclairage

    void backlightPrefersFirmware()
    {
        QTemporaryDir sysfs;
        QVERIFY(sysfs.isValid());

        // Portable Intel typique : pilote brut + interface ACPI
        addBacklight(sysfs, "intel_backlight", "raw", "96000", "24000");
        addBacklight(sysfs, "acpi_video0", "firmware", "100", "50");

        const auto backlight = BacklightLogic::detect(sysfs.path());

        QVERIFY(backlight.has_value());
        QCOMPARE(backlight->device, QStringLiteral("acpi_video0"));
        QCOMPARE(backlight->maxBrightness, 100);
        QCOMPARE(backlight->percent, 50);
    }

    void backlightRawOnly()
    {
        QTemporaryDir sysfs;
        addBacklight(sysfs, "amdgpu_bl1", "raw", "255", "191");

        const auto backlight = BacklightLogic::detect(sysfs.path());

        QVERIFY(backlight.has_value());
        QCOMPARE(backlight->device, QStringLiteral("amdgpu_bl1"));
        QCOMPARE(backlight->percent, 75);
    }

    void backlightFallsBackToBrightness()
    {
        QTemporaryDir sysfs;
        addBacklight(sysfs, "intel_backlight", "raw", "1000", {}, "400");

        QCOMPARE(BacklightLogic::detect(sysfs.path())->percent, 40);
    }

    void backlightUnreadableCurrentValue()
    {
        QTemporaryDir sysfs;
        addBacklight(sysfs, "intel_backlight", "raw", "1000", {});

        const auto backlight = BacklightLogic::detect(sysfs.path());

        QVERIFY(backlight.has_value());
        QCOMPARE(backlight->percent, -1);
    }

    void backlightNone()
    {
        // Machine de bureau (comme celle-ci) : dossier vide
        QTemporaryDir empty;
        QVERIFY(!BacklightLogic::detect(empty.path()).has_value());

        QVERIFY(!BacklightLogic::detect(empty.path() + "/absent").has_value());

        // Entrées invalides : max absent ou nul
        QTemporaryDir broken;
        addBacklight(broken, "nomax", "raw", {}, "10");
        addBacklight(broken, "zero", "firmware", "0", "0");
        QVERIFY(!BacklightLogic::detect(broken.path()).has_value());
    }

    void backlightConversions()
    {
        QCOMPARE(BacklightLogic::toPercent(0, 255), 0);
        QCOMPARE(BacklightLogic::toPercent(255, 255), 100);
        QCOMPARE(BacklightLogic::toPercent(128, 255), 50);
        QCOMPARE(BacklightLogic::toPercent(300, 255), 100);  // borné
        QCOMPARE(BacklightLogic::toPercent(10, 0), 0);       // max invalide

        QCOMPARE(BacklightLogic::toRaw(0, 96000), 0u);
        QCOMPARE(BacklightLogic::toRaw(100, 96000), 96000u);
        QCOMPARE(BacklightLogic::toRaw(33, 255), 84u);
        QCOMPARE(BacklightLogic::toRaw(150, 255), 255u);     // borné
        QCOMPARE(BacklightLogic::toRaw(-5, 255), 0u);
        QCOMPARE(BacklightLogic::toRaw(50, 0), 0u);
    }

    // --------------------------------------------------------- logind

    void logindAnswers_data()
    {
        QTest::addColumn<QString>("answer");
        QTest::addColumn<bool>("allowed");

        QTest::newRow("yes") << "yes" << true;
        QTest::newRow("challenge (mot de passe)") << "challenge" << true;
        QTest::newRow("no") << "no" << false;
        QTest::newRow("na (non pris en charge)") << "na" << false;
        QTest::newRow("vide (erreur D-Bus)") << "" << false;
    }

    void logindAnswers()
    {
        QFETCH(QString, answer);
        QFETCH(bool, allowed);

        QCOMPARE(LogindLogic::allows(answer), allowed);
    }

    void batteryTimeRemaining()
    {
        // 30 Wh restants à 7,5 W : 4 h
        QCOMPARE(PowerControl::minutesRemaining(30000000, 50000000, 7500000, false), 240);
        // En charge : il manque 20 Wh à 40 W, 30 min
        QCOMPARE(PowerControl::minutesRemaining(30000000, 50000000, 40000000, true), 30);
        // Pas de rythme, ou une journée et plus : rien à dire
        QCOMPARE(PowerControl::minutesRemaining(30000000, 50000000, 0, false), -1);
        QCOMPARE(PowerControl::minutesRemaining(30000000, 50000000, 500000, false), -1);
        QCOMPARE(PowerControl::minutesRemaining(30000000, 0, 7500000, false), -1);
    }
};

QTEST_GUILESS_MAIN(TestControlLogic)

#include "tst_controllogic.moc"
