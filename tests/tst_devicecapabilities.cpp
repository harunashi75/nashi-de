#include "devicecapabilities.h"

#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

QVariantMap volume(const QString &label, const QString &mount, qint64 total, qint64 used)
{
    return { { u"label"_s, label }, { u"mountPoint"_s, mount }, { u"total"_s, total }, { u"used"_s, used } };
}

QVariantMap drive(const QString &path, const QString &name, const QString &bus, bool removable,
                  bool system, const QVariantList &volumes)
{
    return { { u"path"_s, path }, { u"name"_s, name }, { u"bus"_s, bus }, { u"kind"_s, u"drive"_s },
             { u"removable"_s, removable }, { u"ejectable"_s, removable }, { u"canPowerOff"_s, bus == "usb"_L1 },
             { u"system"_s, system }, { u"mediaAvailable"_s, true }, { u"volumes"_s, volumes } };
}

}

class DeviceCapabilitiesTest : public QObject
{
    Q_OBJECT

    QVariantList m_drives;
    std::optional<QVariantList> m_transfers;
    QStringList m_done;

    DeviceCapabilities::Sources sources()
    {
        return {
            .drives = [this] { return m_drives; },
            .refreshDrives = [] {},
            .eject = [this](const QString &path, bool powerOff) {
                m_done << path + (powerOff ? u" off"_s : u" eject"_s);
            },
            .transfers = [this] { return m_transfers; },
            .pauseTransfers = [this](bool paused) { m_done << (paused ? u"pause"_s : u"resume"_s); },
        };
    }

private slots:
    void init()
    {
        m_done.clear();
        m_transfers.reset();
        m_drives = { drive(u"/d/system"_s, u"SSD"_s, u"ata"_s, false, true,
            { volume({}, u"/"_s, 1000, 400), volume(u"EFI"_s, u"/boot/efi"_s, 100, 10) }) };
    }

    void theSystemDiskIsNeverEjected()
    {
        NashiCore core(nullptr);
        DeviceCapabilities devices(sources());
        devices.registerIn(core);
        QVERIFY(core.run({ u"disk.eject"_s, {} }).failed);
        QVERIFY(core.run({ u"disk.eject"_s, u"SSD"_s }).failed);
        QVERIFY(core.run({ u"disk.eject"_s, u"/d/system"_s }).failed);
        QVERIFY(m_done.isEmpty());
        // Une ligne de place, sans la partition de démarrage
        QCOMPARE(core.answers(u"disks"_s).size(), 1);
    }

    void aKeyEjectsAndAnExternalDiskPowersOff()
    {
        NashiCore core(nullptr);
        DeviceCapabilities devices(sources());
        devices.registerIn(core);
        m_drives << drive(u"/d/key"_s, u"Flash"_s, u"usb"_s, true, false,
            { volume(u"PHOTOS"_s, {}, -1, -1) });
        QVERIFY(!core.run({ u"disk.eject"_s, {} }).failed);
        QCOMPARE(m_done, QStringList { u"/d/key eject"_s });

        m_done.clear();
        m_drives << drive(u"/d/backup"_s, u"Backup"_s, u"usb"_s, false, false, {});
        // Deux supports : rien ne part sans choisir
        const ActionResult which = core.run({ u"disk.eject"_s, {} });
        QCOMPARE(which.choices.size(), 2);
        QCOMPARE(which.choiceKind, u"disk.eject"_s);
        QVERIFY(m_done.isEmpty());
        QVERIFY(!core.run({ u"disk.eject"_s, u"back"_s }).failed);
        QVERIFY(!core.run({ u"disk.eject"_s, u"photos"_s }).failed);
        QCOMPARE(m_done, (QStringList { u"/d/backup off"_s, u"/d/key eject"_s }));
    }

    void torrentsNeedTheAppOpen()
    {
        NashiCore core(nullptr);
        DeviceCapabilities devices(sources());
        devices.registerIn(core);
        QVERIFY(core.run({ u"torrents.pause"_s, {} }).failed);
        QVERIFY(m_done.isEmpty());

        m_transfers = QVariantList { QVariantMap { { u"name"_s, u"ISO"_s }, { u"state"_s, u"downloading"_s },
            { u"progress"_s, 0.42 }, { u"rate"_s, 1000 } } };
        const QVariantList rows = core.answers(u"torrents"_s);
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows.at(0).toMap().value(u"title"_s).toString(), u"ISO"_s);
        QCOMPARE(rows.at(1).toMap().value(u"kind"_s).toString(), u"torrents.pause"_s);
        QVERIFY(!core.run({ u"torrents.pause"_s, {} }).failed);
        QVERIFY(!core.run({ u"torrents.resume"_s, {} }).failed);
        QCOMPARE(m_done, (QStringList { u"pause"_s, u"resume"_s }));
    }
};

QTEST_GUILESS_MAIN(DeviceCapabilitiesTest)
#include "tst_devicecapabilities.moc"
