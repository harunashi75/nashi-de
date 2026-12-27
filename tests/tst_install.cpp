#include "installlogic.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestInstall : public QObject
{
    Q_OBJECT

    static constexpr qint64 MiB = InstallLogic::MiB;
    static constexpr qint64 GiB = InstallLogic::GiB;

    // 400 Gio : EFI 100 Mio, Windows 200 Gio, un /home de 50 Gio, le reste libre
    static QVariantMap windowsDisk()
    {
        const QByteArray json = QStringLiteral(R"({"blockdevices": [
            {"path":"/dev/sda","type":"disk","size":%1,"pttype":"gpt","children":[
                {"path":"/dev/sda1","type":"part","size":104857600,"start":2048,"fstype":"vfat",
                 "parttype":"c12a7328-f81f-11d2-ba4b-00a0c93ec93b"},
                {"path":"/dev/sda2","type":"part","size":%2,"start":206848,"fstype":"ntfs","label":"Windows"},
                {"path":"/dev/sda3","type":"part","size":%3,"start":%4,"fstype":"ext4","label":"home"}
            ]}]})").arg(400 * GiB).arg(200 * GiB).arg(50 * GiB).arg(206848 + 200 * GiB / 512).toUtf8();
        return InstallLogic::parseDisks(json, {}).first().toMap();
    }

    // Les rangées en bref : « free », le chemin, ou « new /<usage> »
    static QStringList kinds(const QVariantList &rows)
    {
        QStringList list;
        for (const QVariant &value : rows) {
            const QVariantMap row = value.toMap();
            list.append(row.value(u"kind"_s) == u"free"_s ? u"free"_s
                : row.value(u"isNew"_s).toBool() ? u"new /"_s + row.value(u"use"_s).toString()
                : row.value(u"path"_s).toString());
        }
        return list;
    }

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

    // À côté d'un autre système : espace libre, partitions remplaçables
    void dualBoot()
    {
        constexpr qint64 GiB = 1024LL * 1024 * 1024;
        // 500 Gio : EFI 100 Mio, réservé Microsoft 16 Mio, Windows 200 Gio,
        // une partition Linux de 100 Gio, puis 150 Gio libres environ
        const QByteArray json = QStringLiteral(R"({"blockdevices": [
            {"name":"nvme0n1","path":"/dev/nvme0n1","type":"disk","size":%1,"pttype":"gpt",
             "model":"SSD","tran":"nvme","rm":false,"mountpoints":[null],
             "children":[
                {"name":"nvme0n1p1","path":"/dev/nvme0n1p1","type":"part","size":104857600,"start":2048,
                 "parttype":"C12A7328-F81F-11D2-BA4B-00A0C93EC93B","fstype":"vfat","mountpoints":[null]},
                {"name":"nvme0n1p2","path":"/dev/nvme0n1p2","type":"part","size":16777216,"start":206848,
                 "parttype":"e3c9e316-0b5c-4db8-817d-f92df00215ae","mountpoints":[null]},
                {"name":"nvme0n1p3","path":"/dev/nvme0n1p3","type":"part","size":%2,"start":239616,
                 "parttype":"ebd0a0a2-b9e5-4433-87c0-68b6b72699c7","fstype":"ntfs","label":"Windows","mountpoints":[null]},
                {"name":"nvme0n1p4","path":"/dev/nvme0n1p4","type":"part","size":%3,"start":%4,
                 "parttype":"0fc63daf-8483-4772-8e79-3d69d8477de4","fstype":"ext4","mountpoints":[null]}
             ]},
            {"name":"sda","path":"/dev/sda","type":"disk","size":256060514304,"pttype":"dos",
             "model":"Old","tran":"sata","rm":false,"mountpoints":[null],
             "children":[{"name":"sda1","path":"/dev/sda1","type":"part","size":100000000000,"start":2048,
                          "fstype":"ntfs","mountpoints":[null]}]}
        ]})").arg(500 * GiB).arg(200 * GiB).arg(100 * GiB).arg(239616 + 200 * GiB / 512).toUtf8();

        const QVariantList disks = InstallLogic::parseDisks(json, {});
        QCOMPARE(disks.size(), 2);
        const QVariantMap ssd = disks.at(0).toMap();
        QVERIFY(ssd.value(u"gpt"_s).toBool());
        QCOMPARE(ssd.value(u"esp"_s).toString(), u"/dev/nvme0n1p1"_s);
        const qint64 free = ssd.value(u"freeBytes"_s).toLongLong();
        // Ce qui suit la partition Linux, moins le Mio de la table de secours
        const qint64 expected = 500 * GiB - (239616LL * 512 + 300 * GiB) - 1024 * 1024;
        QCOMPARE(free, expected);
        QVERIFY(ssd.value(u"freeUsable"_s).toBool());

        // La partition EFI n'est jamais proposée ; la petite réservée n'est pas utilisable
        const QVariantList partitions = ssd.value(u"partitions"_s).toList();
        QCOMPARE(partitions.size(), 3);
        QVERIFY(!partitions.at(0).toMap().value(u"usable"_s).toBool());
        const QVariantMap windows = partitions.at(1).toMap();
        QCOMPARE(windows.value(u"path"_s).toString(), u"/dev/nvme0n1p3"_s);
        QCOMPARE(windows.value(u"fstype"_s).toString(), u"ntfs"_s);
        QCOMPARE(windows.value(u"label"_s).toString(), u"Windows"_s);
        QVERIFY(windows.value(u"usable"_s).toBool());
        QVERIFY(partitions.at(2).toMap().value(u"usable"_s).toBool());
        // Seul l'ext4 peut servir de /home gardé, pas le NTFS de Windows
        QVERIFY(!windows.value(u"homeUsable"_s).toBool());
        QVERIFY(partitions.at(2).toMap().value(u"homeUsable"_s).toBool());

        // MBR : sgdisk la convertirait, on ne propose que le disque entier
        const QVariantMap old = disks.at(1).toMap();
        QVERIFY(!old.value(u"gpt"_s).toBool());
        QVERIFY(!old.value(u"freeUsable"_s).toBool());
        QVERIFY(!old.value(u"partitions"_s).toList().first().toMap().value(u"usable"_s).toBool());
        QVERIFY(old.value(u"usable"_s).toBool());
    }

    void largestFree()
    {
        constexpr qint64 MiB = 1024 * 1024;
        // Disque vide : tout sauf 1 Mio de chaque côté
        QCOMPARE(InstallLogic::largestFree(100 * MiB, {}), 98 * MiB);
        // Un trou au milieu plus grand que la fin
        QCOMPARE(InstallLogic::largestFree(100 * MiB, { { 2048, 10 * MiB }, { 2048 * 61, 30 * MiB } }), 50 * MiB);
        // Plein
        QCOMPARE(InstallLogic::largestFree(100 * MiB, { { 2048, 98 * MiB } }), 0);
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
                                  "AUTOLOGIN=1\n"
                                  "MODE=disk\n"
                                  "PARTITION=\n"
                                  "ENCRYPT=0\n"
                                  "UPDATE=0\n"
                                  "HOME_PARTITION=\n"
                                  "HOME_FORMAT=0\n"
                                  "DELETE=\n"
                                  "FORMAT=\n"
                                  "CREATE=\n"
                                  "ROOT_PARTITION=\n"
                                  "EFI_PARTITION=\n"
                                  "INPUT_METHOD=\n"));
        // Le mot de passe en clair n'est jamais écrit
        QVERIFY(!text.contains("secret"));

        // À côté de Windows, chiffré
        choices.insert(u"mode"_s, u"partition"_s);
        choices.insert(u"partition"_s, u"/dev/nvme0n1p5"_s);
        choices.insert(u"encrypt"_s, true);
        choices.insert(u"passphrase"_s, u"phrase tres secrete"_s);
        choices.insert(u"update"_s, true);
        choices.insert(u"homePartition"_s, u"/dev/sda1"_s);
        const QByteArray shared = InstallLogic::configText(choices, u"$y$hash"_s);
        QVERIFY(shared.contains("MODE=partition\nPARTITION=/dev/nvme0n1p5\nENCRYPT=1\nUPDATE=1\n"
                                "HOME_PARTITION=/dev/sda1\n"));
        // La phrase secrète passe par l'entrée standard, jamais par ce fichier
        QVERIFY(!shared.contains("tres secrete"));

        // Japonais : fcitx5 avec Mozc
        choices.insert(u"locale"_s, u"ja_JP.UTF-8"_s);
        QVERIFY(InstallLogic::configText(choices, u"$y$hash"_s).endsWith("INPUT_METHOD=mozc\n"));

        // Une ligne de plus glissée dans un nom : refusé
        choices.insert(u"fullName"_s, u"Haru\nDISK=/dev/sda"_s);
        QVERIFY(InstallLogic::configText(choices, u"$y$hash"_s).isEmpty());
    }

    // Le dessin du disque : partitions et espaces libres, alignés
    void layout()
    {
        const QVariantMap disk = windowsDisk();
        const QVariantList rows = disk.value(u"layout"_s).toList();
        QCOMPARE(kinds(rows), QStringList({ u"/dev/sda1"_s, u"/dev/sda2"_s, u"/dev/sda3"_s, u"free"_s }));
        QVERIFY(rows.at(0).toMap().value(u"esp"_s).toBool());
        QVERIFY(disk.value(u"manual"_s).toBool());
        const QVariantMap space = rows.at(3).toMap();
        QCOMPARE(space.value(u"start"_s).toLongLong() % MiB, 0);
        QCOMPARE(space.value(u"start"_s).toLongLong(), 1 * MiB + 100 * MiB + 200 * GiB + 50 * GiB);
        QCOMPARE(space.value(u"start"_s).toLongLong() + space.value(u"size"_s).toLongLong(), 400 * GiB - MiB);

        // Un disque vide se partage à la main ; un disque formaté sans table, non
        const auto bare = [](const QByteArray &extra) {
            return InstallLogic::parseDisks(R"({"blockdevices": [{"path":"/dev/sdb","type":"disk","size":100000000000)"
                                                + extra + "}]}", {}).first().toMap();
        };
        QVERIFY(bare("").value(u"manual"_s).toBool());
        QCOMPARE(kinds(bare("").value(u"layout"_s).toList()), QStringList({ u"free"_s }));
        QVERIFY(!bare(R"(,"fstype":"ext4")").value(u"manual"_s).toBool());
        QVERIFY(!bare(R"(,"pttype":"dos")").value(u"manual"_s).toBool());
    }

    // Disque vide : EFI, système, puis /home, chacun proposé à son tour
    void manualBlank()
    {
        const qint64 size = 500'000'000'000;
        QVariantList rows = InstallLogic::interleave({}, size);
        QCOMPARE(InstallLogic::manualProblem(rows), u"root"_s);
        rows = InstallLogic::manualCreate(rows, 0, 1'000'000'000, size);
        QCOMPARE(rows.first().toMap().value(u"use"_s).toString(), u"efi"_s);
        rows = InstallLogic::manualCreate(rows, 1, 20'000'000'000, size);
        QCOMPARE(rows.at(1).toMap().value(u"use"_s).toString(), u"/"_s);
        // « 20 Go » tapés suffisent, « 1 Go » d'EFI aussi
        QCOMPARE(InstallLogic::manualProblem(rows), QString());
        rows = InstallLogic::manualCreate(rows, 2, rows.at(2).toMap().value(u"size"_s).toLongLong(), size);
        QCOMPARE(kinds(rows), QStringList({ u"new /efi"_s, u"new //"_s, u"new //home"_s }));

        const QByteArray text = InstallLogic::configText({ { u"mode"_s, u"manual"_s }, { u"manual"_s, rows },
            { u"diskLayout"_s, InstallLogic::interleave({}, size) } }, {});
        QVERIFY2(text.contains("\nCREATE=1:954:efi 955:19074:root 20029:456807:home\n"), text.constData());
        QVERIFY(text.contains("MODE=manual\n"));

        // Trop grand : tout l'espace ; un espace n'est pas une partition
        QCOMPARE(InstallLogic::manualCreate(InstallLogic::interleave({}, size), 0, size * 2, size).size(), 1);
        QCOMPARE(InstallLogic::manualDelete(InstallLogic::interleave({}, size), 0, size).size(), 1);
        QCOMPARE(InstallLogic::manualCreate(rows, 9, 1, size), rows);
    }

    // À côté de Windows : son EFI est gardée, un /home existant aussi
    void manualBeside()
    {
        const QVariantMap disk = windowsDisk();
        const QVariantList before = disk.value(u"layout"_s).toList();
        const qint64 size = disk.value(u"size"_s).toLongLong();
        const auto lost = [&](const QVariantList &rows) {
            return kinds(InstallLogic::lostPartitions(disk, u"manual"_s, {}, rows));
        };
        QVariantList rows = InstallLogic::manualUse(before, 0, u"efi"_s);
        rows = InstallLogic::manualUse(rows, 2, u"/home"_s);
        rows = InstallLogic::manualCreate(rows, 3, 60 * GiB, size);
        QCOMPARE(rows.at(3).toMap().value(u"use"_s).toString(), u"/"_s);
        QCOMPARE(InstallLogic::manualProblem(rows), QString());
        QCOMPARE(lost(rows), QStringList());

        const auto config = [&](const QVariantList &plan) {
            return InstallLogic::configText({ { u"mode"_s, u"manual"_s }, { u"manual"_s, plan },
                                              { u"diskLayout"_s, before } }, {});
        };
        QByteArray text = config(rows);
        QVERIFY(text.contains("EFI_PARTITION=/dev/sda1\n"));
        QVERIFY(text.contains("HOME_PARTITION=/dev/sda3\nHOME_FORMAT=0\nDELETE=\nFORMAT=\n"));

        // Le dessin : la partition de démarrage prise sur le système
        QStringList roles;
        const QVariantList planned = InstallLogic::plannedLayout(disk, u"manual"_s, {}, rows);
        for (const QVariant &entry : planned)
            roles.append(entry.toMap().value(u"role"_s).toString());
        QCOMPARE(roles, QStringList({ u"efi"_s, u"kept"_s, u"home"_s, u"boot"_s, u"system"_s, u"free"_s }));

        // Une EFI existante n'est jamais formatée, le système toujours
        QCOMPARE(InstallLogic::manualFormat(rows, 0, true), rows);
        QCOMPARE(InstallLogic::manualFormat(rows, 3, false), rows);
        // Windows ne peut pas servir d'EFI, ni l'EFI de système
        QCOMPARE(InstallLogic::manualUse(rows, 1, u"efi"_s), rows);
        QCOMPARE(InstallLogic::manualUse(rows, 0, u"/"_s), rows);
        // En NTFS, il ne devient /home qu'une fois formaté
        const QVariantList ntfsHome = InstallLogic::manualUse(rows, 1, u"/home"_s);
        QVERIFY(ntfsHome.at(1).toMap().value(u"format"_s).toBool());
        QCOMPARE(ntfsHome.at(2).toMap().value(u"use"_s).toString(), QString());
        QCOMPARE(lost(ntfsHome), QStringList({ u"/dev/sda2"_s }));

        // Le /home formaté, ou supprimé : perdu, et dit
        const QVariantList formatted = InstallLogic::manualFormat(rows, 2, true);
        QCOMPARE(lost(formatted), QStringList({ u"/dev/sda3"_s }));
        QVERIFY(config(formatted).contains("HOME_FORMAT=1\n"));
        const QVariantList deleted = InstallLogic::manualDelete(rows, 2, size);
        QCOMPARE(lost(deleted), QStringList({ u"/dev/sda3"_s }));
        QVERIFY(config(deleted).contains("DELETE=/dev/sda3\n"));
        QCOMPARE(kinds(deleted), QStringList({ u"/dev/sda1"_s, u"/dev/sda2"_s, u"free"_s, u"new //"_s, u"free"_s }));

        // Deux suppressions voisines font un seul espace libre
        QVariantList merged = InstallLogic::manualDelete(before, 2, size);
        merged = InstallLogic::manualDelete(merged, 1, size);
        QCOMPARE(kinds(merged), QStringList({ u"/dev/sda1"_s, u"free"_s }));

        // Le système à la place de Windows
        const QVariantList replaced = InstallLogic::manualUse(InstallLogic::manualUse(before, 0, u"efi"_s), 1, u"/"_s);
        QVERIFY(config(replaced).contains("ROOT_PARTITION=/dev/sda2\n"));
        QCOMPARE(lost(replaced), QStringList({ u"/dev/sda2"_s }));
    }

    void manualProblems()
    {
        const QVariantMap disk = windowsDisk();
        const qint64 size = disk.value(u"size"_s).toLongLong();
        const QVariantList before = disk.value(u"layout"_s).toList();
        // 20 Go vont sans EFI à garder, pas avec
        QVariantList rows = InstallLogic::manualUse(
            InstallLogic::manualCreate(before, 3, 20'000'000'000, size), 3, u"/"_s);
        QCOMPARE(InstallLogic::manualProblem(rows), u"efi"_s);
        rows = InstallLogic::manualUse(rows, 0, u"efi"_s);
        QCOMPARE(InstallLogic::manualProblem(rows), u"rootSmallShared"_s);
        rows = InstallLogic::manualUse(
            InstallLogic::manualCreate(before, 3, 21'000'000'000, size), 3, u"/"_s);
        QCOMPARE(InstallLogic::manualProblem(InstallLogic::manualUse(rows, 0, u"efi"_s)), QString());
        rows = InstallLogic::manualUse(InstallLogic::manualCreate(before, 3, 5 * GiB, size), 3, u"/"_s);
        QCOMPARE(InstallLogic::manualProblem(rows), u"rootSmall"_s);
        rows = InstallLogic::manualCreate(before, 3, 200 * MiB, size);
        rows = InstallLogic::manualUse(rows, 3, u"efi"_s);
        rows = InstallLogic::manualUse(InstallLogic::manualCreate(rows, 4, 30 * GiB, size), 4, u"/"_s);
        QCOMPARE(InstallLogic::manualProblem(rows), u"efiSmall"_s);
    }

    // Les choix simples, dessinés comme nashi-install-run les fait
    void planned()
    {
        const QVariantMap disk = windowsDisk();
        const auto roles = [&](const QString &mode, const QString &partition = {}) {
            QStringList list;
            const QVariantList entries = InstallLogic::plannedLayout(disk, mode, partition, {});
            for (const QVariant &entry : entries)
                list.append(entry.toMap().value(u"role"_s).toString());
            return list;
        };
        QCOMPARE(roles(u"disk"_s), QStringList({ u"efi"_s, u"system"_s }));
        QCOMPARE(roles(u"free"_s), QStringList({ u"kept"_s, u"kept"_s, u"kept"_s, u"boot"_s, u"system"_s }));
        QCOMPARE(roles(u"partition"_s, u"/dev/sda3"_s),
                 QStringList({ u"kept"_s, u"kept"_s, u"boot"_s, u"system"_s, u"free"_s }));
        QCOMPARE(InstallLogic::lostPartitions(disk, u"free"_s, {}, {}).size(), 0);
        QCOMPARE(InstallLogic::lostPartitions(disk, u"disk"_s, {}, {}).size(), 3);
        QCOMPARE(kinds(InstallLogic::lostPartitions(disk, u"partition"_s, u"/dev/sda3"_s, {})),
                 QStringList({ u"/dev/sda3"_s }));
    }

    void inputMethods()
    {
        QCOMPARE(InstallLogic::inputMethodFor(u"ja_JP.UTF-8"_s), u"mozc"_s);
        QCOMPARE(InstallLogic::inputMethodFor(u"ko_KR.UTF-8"_s), u"hangul"_s);
        QCOMPARE(InstallLogic::inputMethodFor(u"zh_CN.UTF-8"_s), u"pinyin"_s);
        QCOMPARE(InstallLogic::inputMethodFor(u"zh_TW.UTF-8"_s), u"chewing"_s);
        QCOMPARE(InstallLogic::inputMethodFor(u"fr_CA.UTF-8"_s), QString());
        QCOMPARE(InstallLogic::inputMethodFor(QString()), QString());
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

        event = InstallLogic::parseEvent(u"warning update"_s);
        QCOMPARE(event.type, Event::Warning);
        QCOMPARE(event.code, u"update"_s);

        QCOMPARE(InstallLogic::parseEvent(u"done"_s).type, Event::Done);
        QCOMPARE(InstallLogic::parseEvent(u"Parallel unsquashfs"_s).type, Event::Unknown);
        QCOMPARE(InstallLogic::parseEvent(QString()).type, Event::Unknown);
    }
};

QTEST_GUILESS_MAIN(TestInstall)
#include "tst_install.moc"
