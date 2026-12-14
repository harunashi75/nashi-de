#include "installlogic.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestInstall : public QObject
{
    Q_OBJECT

private slots:
    void disks()
    {
        // Un SSD libre, la clé live (sdb1 montée), un disque monté, un
        // petit disque, un zram et un lecteur optique à ignorer
        const QByteArray json = R"({"blockdevices": [
            {"name":"nvme0n1","path":"/dev/nvme0n1","type":"disk","size":512110190592,
             "model":"Samsung SSD 980 ","tran":"nvme","rm":false,"mountpoints":[null],
             "children":[{"name":"nvme0n1p1","path":"/dev/nvme0n1p1","type":"part","size":1073741824,"mountpoints":[null]}]},
            {"name":"sdb","path":"/dev/sdb","type":"disk","size":"31004295168",
             "model":"USB Key","tran":"usb","rm":"1","mountpoints":[null],
             "children":[{"name":"sdb1","path":"/dev/sdb1","type":"part","size":1200000000,"mountpoints":["/run/archiso/bootmnt"]}]},
            {"name":"sda","path":"/dev/sda","type":"disk","size":256060514304,
             "model":"Data","tran":"sata","rm":false,"mountpoints":[null],
             "children":[{"name":"sda1","path":"/dev/sda1","type":"part","size":256060514304,"mountpoints":["/mnt/data"]}]},
            {"name":"sdc","path":"/dev/sdc","type":"disk","size":8000000000,
             "model":"Small","tran":"usb","rm":true,"mountpoints":[null]},
            {"name":"zram0","path":"/dev/zram0","type":"disk","size":8000000000000,"mountpoints":["[SWAP]"]},
            {"name":"sr0","path":"/dev/sr0","type":"rom","size":1000,"mountpoints":[null]}
        ]})";

        const QVariantList disks = InstallLogic::parseDisks(json, u"/dev/sdb1"_s);
        QCOMPARE(disks.size(), 4);

        const QVariantMap ssd = disks.at(0).toMap();
        QCOMPARE(ssd.value(u"path"_s).toString(), u"/dev/nvme0n1"_s);
        QCOMPARE(ssd.value(u"model"_s).toString(), u"Samsung SSD 980"_s);
        QCOMPARE(ssd.value(u"size"_s).toLongLong(), 512110190592LL);
        QCOMPARE(ssd.value(u"transport"_s).toString(), u"nvme"_s);
        QVERIFY(ssd.value(u"usable"_s).toBool());

        const QVariantMap key = disks.at(1).toMap();
        QVERIFY(key.value(u"live"_s).toBool());
        QVERIFY(key.value(u"removable"_s).toBool());
        QCOMPARE(key.value(u"size"_s).toLongLong(), 31004295168LL);
        QVERIFY(!key.value(u"usable"_s).toBool());

        const QVariantMap data = disks.at(2).toMap();
        QVERIFY(data.value(u"inUse"_s).toBool());
        QVERIFY(!data.value(u"live"_s).toBool());
        QVERIFY(!data.value(u"usable"_s).toBool());

        const QVariantMap small = disks.at(3).toMap();
        QVERIFY(small.value(u"tooSmall"_s).toBool());
        QVERIFY(!small.value(u"usable"_s).toBool());

        QVERIFY(InstallLogic::parseDisks("not json", {}).isEmpty());

        // Ventoy : l'ISO est un fichier de la partition exFAT, exposé par
        // /dev/mapper/ventoy (dm-0), démonté après copytoram
        const QByteArray ventoy = R"({"blockdevices": [
            {"name":"sdb","kname":"sdb","path":"/dev/sdb","type":"disk","size":64023257088,
             "model":"Ultra","tran":"usb","rm":true,"mountpoints":[null],
             "children":[
                {"name":"sdb1","kname":"sdb1","path":"/dev/sdb1","type":"part","size":63989669888,"mountpoints":[null]},
                {"name":"sdb2","kname":"sdb2","path":"/dev/sdb2","type":"part","size":33554432,"mountpoints":[null]},
                {"name":"ventoy","kname":"dm-0","path":"/dev/mapper/ventoy","type":"dm","size":1500000000,"mountpoints":[null]}
             ]}
        ]})";
        const QVariantMap key2 = InstallLogic::parseDisks(ventoy, u"/dev/dm-0"_s).at(0).toMap();
        QVERIFY(key2.value(u"live"_s).toBool());
        QVERIFY(!key2.value(u"inUse"_s).toBool());
        QVERIFY(!key2.value(u"usable"_s).toBool());
    }

    void liveUuid()
    {
        QCOMPARE(InstallLogic::liveSearchUuid(
                     u"BOOT_IMAGE=/arch/boot/x86_64/vmlinuz-linux archisobasedir=arch archisosearchuuid=2026-12-06-14-02-11-00 quiet\n"_s),
                 u"2026-12-06-14-02-11-00"_s);
        QCOMPARE(InstallLogic::liveSearchUuid(u"archisosearchuuid=ABCD-1234"_s), u"ABCD-1234"_s);
        QCOMPARE(InstallLogic::liveSearchUuid(u"root=UUID=1234 rw"_s), QString());
        // Pas de chemin glissé dans /dev/disk/by-uuid/
        QCOMPARE(InstallLogic::liveSearchUuid(u"archisosearchuuid=../../sda"_s), QString());
    }

    void locales()
    {
        const QByteArray supported = "af_ZA.UTF-8 UTF-8\n"
                                     "bhb_IN.UTF-8 UTF-8\n"
                                     "en_AU.UTF-8 UTF-8\n"
                                     "en_US.UTF-8 UTF-8\n"
                                     "fr_CA.UTF-8 UTF-8\n"
                                     "fr_CA ISO-8859-1\n"
                                     "fr_FR.UTF-8 UTF-8\n"
                                     "fr_CA.UTF-8 UTF-8\n"
                                     "de_DE@euro ISO-8859-15\n"
                                     "C.UTF-8 UTF-8\n"
                                     "\n";
        const QVariantList locales = InstallLogic::parseSupportedLocales(supported);
        QStringList ids;
        for (const QVariant &entry : locales)
            ids.append(entry.toMap().value(u"id"_s).toString());
        // Les langues traduites d'abord ; « bhb_IN », sans nom, est écartée
        QCOMPARE(ids, QStringList({ u"fr_FR.UTF-8"_s, u"en_US.UTF-8"_s, u"fr_CA.UTF-8"_s,
                                    u"en_AU.UTF-8"_s, u"af_ZA.UTF-8"_s }));
        QCOMPARE(locales.at(2).toMap().value(u"label"_s).toString(),
                 u"français canadien (Canada)"_s);
    }

    void usernames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("problem");

        QTest::newRow("ok") << u"haru"_s << QString();
        QTest::newRow("digits") << u"haru-75_x"_s << QString();
        QTest::newRow("empty") << QString() << u"empty"_s;
        QTest::newRow("long") << QString(33, u'a') << u"long"_s;
        QTest::newRow("upper") << u"Haru"_s << u"start"_s;
        QTest::newRow("digit first") << u"7haru"_s << u"start"_s;
        QTest::newRow("accent") << u"hélène"_s << u"characters"_s;
        QTest::newRow("space") << u"ha ru"_s << u"characters"_s;
        QTest::newRow("root") << u"root"_s << u"taken"_s;
        QTest::newRow("system") << u"sddm"_s << u"taken"_s;
    }

    void usernames()
    {
        QFETCH(QString, name);
        QFETCH(QString, problem);
        const QSet<QString> taken = InstallLogic::passwdNames(
            "root:x:0:0::/root:/bin/bash\nsddm:x:964:964::/var/lib/sddm:/usr/bin/nologin\n");
        QCOMPARE(InstallLogic::usernameProblem(name, taken), problem);
    }

    void hostnames()
    {
        QCOMPARE(InstallLogic::hostnameProblem(u"haru-pc"_s), QString());
        QCOMPARE(InstallLogic::hostnameProblem(QString()), u"empty"_s);
        QCOMPARE(InstallLogic::hostnameProblem(u"-pc"_s), u"characters"_s);
        QCOMPARE(InstallLogic::hostnameProblem(u"pc-"_s), u"characters"_s);
        QCOMPARE(InstallLogic::hostnameProblem(u"Haru"_s), u"characters"_s);
        QCOMPARE(InstallLogic::hostnameProblem(QString(64, u'a')), u"characters"_s);
    }

    void suggestions()
    {
        QCOMPARE(InstallLogic::suggestUsername(u"  Hélène Dupré"_s), u"helene"_s);
        QCOMPARE(InstallLogic::suggestUsername(u"42 Haru"_s), QString());
        QCOMPARE(InstallLogic::suggestHostname(u"helene"_s), u"helene-pc"_s);
        QCOMPARE(InstallLogic::suggestHostname(u"_a_b"_s), u"a-b-pc"_s);
        QCOMPARE(InstallLogic::suggestHostname(QString()), u"nashi-pc"_s);
        // La suggestion est toujours valable
        QCOMPARE(InstallLogic::hostnameProblem(InstallLogic::suggestHostname(QString(80, u'x'))), QString());
    }

    void config()
    {
        QVariantMap choices {
            { u"disk"_s, u"/dev/nvme0n1"_s },
            { u"hostname"_s, u"haru-pc"_s },
            { u"username"_s, u"haru"_s },
            { u"fullName"_s, u"Haru Nashi"_s },
            { u"password"_s, u"secret"_s },
            { u"locale"_s, u"fr_CA.UTF-8"_s },
            { u"layout"_s, u"ca"_s },
            { u"variant"_s, u"fr"_s },
            { u"timezone"_s, u"America/Toronto"_s },
            { u"autologin"_s, true },
        };
        const QByteArray text = InstallLogic::configText(choices, u"$y$hash"_s);
        QCOMPARE(text, QByteArray("DISK=/dev/nvme0n1\n"
                                  "HOSTNAME=haru-pc\n"
                                  "USERNAME=haru\n"
                                  "FULLNAME=Haru Nashi\n"
                                  "PASSWORD_HASH=$y$hash\n"
                                  "LOCALE=fr_CA.UTF-8\n"
                                  "KEYMAP_LAYOUT=ca\n"
                                  "KEYMAP_VARIANT=fr\n"
                                  "TIMEZONE=America/Toronto\n"
                                  "AUTOLOGIN=1\n"));
        // Le mot de passe en clair n'est jamais écrit
        QVERIFY(!text.contains("secret"));

        // Une ligne de plus glissée dans un nom : refusé
        choices.insert(u"fullName"_s, u"Haru\nDISK=/dev/sda"_s);
        QVERIFY(InstallLogic::configText(choices, u"$y$hash"_s).isEmpty());
    }

    void events()
    {
        using InstallLogic::Event;
        auto event = InstallLogic::parseEvent(u"step copy"_s);
        QCOMPARE(event.type, Event::Step);
        QCOMPARE(event.step, u"copy"_s);

        event = InstallLogic::parseEvent(u"progress 42"_s);
        QCOMPARE(event.type, Event::Progress);
        QCOMPARE(event.progress, 42);
        QCOMPARE(InstallLogic::parseEvent(u"progress 140"_s).progress, 100);
        QCOMPARE(InstallLogic::parseEvent(u"progress abc"_s).type, Event::Unknown);

        event = InstallLogic::parseEvent(u"error mounted /dev/sda est monté"_s);
        QCOMPARE(event.type, Event::Error);
        QCOMPARE(event.code, u"mounted"_s);
        QCOMPARE(event.detail, u"/dev/sda est monté"_s);

        QCOMPARE(InstallLogic::parseEvent(u"done"_s).type, Event::Done);
        QCOMPARE(InstallLogic::parseEvent(u"Parallel unsquashfs"_s).type, Event::Unknown);
        QCOMPARE(InstallLogic::parseEvent(QString()).type, Event::Unknown);
    }
};

QTEST_GUILESS_MAIN(TestInstall)
#include "tst_install.moc"
