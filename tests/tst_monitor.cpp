#include "processmodel.h"
#include "resourcemonitor.h"
#include "systemstats.h"

#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class TestMonitor : public QObject
{
    Q_OBJECT

private slots:
    void usageFromProc()
    {
        QTemporaryDir proc;
        const auto write = [&proc](const QString &name, const QByteArray &content) {
            QFile file(proc.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(content);
        };
        write("stat", "cpu  100 0 100 700 100 0 0 0 0 0\n");
        write("meminfo", "MemTotal: 1000 kB\nMemAvailable: 250 kB\nSwapTotal: 0 kB\nSwapFree: 0 kB\n");

        SystemStats stats(nullptr, proc.path());
        stats.refresh();
        QCOMPARE(stats.cpu(), 0.0);
        QCOMPARE(stats.memory(), 75.0);
        QCOMPARE(stats.swap(), 0.0);

        write("stat", "cpu  150 0 150 750 150 0 0 0 0 0\n");
        stats.refresh();
        QCOMPARE(stats.cpu(), 50.0);
    }

    void gpuAndUsbFromSys()
    {
        QTemporaryDir sys;
        const auto write = [&sys](const QString &name, const QByteArray &content) {
            QVERIFY(QDir(sys.path()).mkpath(QFileInfo(name).path()));
            QFile file(sys.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(content);
        };
        write("class/drm/card0/device/gpu_busy_percent", "37\n");
        write("class/drm/card0/device/hwmon/hwmon3/temp1_input", "52000\n");
        // Dossier réel sous un bus « usb », et un disque interne à ignorer
        write("block/usb1/size", "100\n"); // ni stat ni lien : ignoré
        write("devices/usb2/sdz/size", "2048\n");
        write("devices/usb2/sdz/device/model", "Cle Test  \n");
        write("devices/usb2/sdz/stat", "1 0 100 0 1 0 200 0 0 1000 0\n");
        write("devices/ata1/sdy/size", "2048\n");
        write("devices/ata1/sdy/stat", "1 0 100 0 1 0 200 0 0 1000 0\n");
        QVERIFY(QFile::link(sys.filePath("devices/usb2/sdz"), sys.filePath("block/sdz")));
        QVERIFY(QFile::link(sys.filePath("devices/ata1/sdy"), sys.filePath("block/sdy")));

        SystemStats stats(nullptr, sys.path(), sys.path());
        stats.refresh();
        QVERIFY(stats.gpuAvailable());
        QCOMPARE(stats.gpu(), 37.0);
        QCOMPARE(stats.gpuTemperature(), 52.0);
        QCOMPARE(stats.usbDisks().size(), 1);
        QCOMPARE(stats.usbDisks().first().toMap().value("name").toString(), QStringLiteral("Cle Test"));
        QCOMPARE(stats.usbDisks().first().toMap().value("activity").toDouble(), 0.0);

        QTest::qWait(100);
        write("devices/usb2/sdz/stat", "1 0 100 0 1 0 400 0 0 999999 0\n");
        stats.refresh();
        const QVariantMap disk = stats.usbDisks().first().toMap();
        QCOMPARE(disk.value("activity").toDouble(), 100.0);
        QVERIFY(disk.value("writeRate").toDouble() > 0);
        QCOMPARE(disk.value("readRate").toDouble(), 0.0);
    }

    void resourcesFromFakeProcAndSys()
    {
        QTemporaryDir root;
        const auto write = [&root](const QString &name, const QByteArray &content) {
            QVERIFY(QDir(root.path()).mkpath(QFileInfo(name).path()));
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(content);
        };
        write("stat", "cpu  100 0 100 700 100 0 0 0 0 0\ncpu0 50 0 50 350 50 0 0 0 0 0\ncpu1 50 0 50 350 50 0 0 0 0 0\n");
        write("meminfo", "MemTotal: 1000 kB\nMemFree: 100 kB\nMemAvailable: 250 kB\nBuffers: 50 kB\nCached: 200 kB\n"
                         "SwapTotal: 100 kB\nSwapFree: 50 kB\n");
        write("cpuinfo", "processor : 0\nmodel name : Test CPU @ 3GHz\nflags : fpu vmx\nphysical id : 0\ncore id : 0\n\n"
                         "processor : 1\nmodel name : Test CPU @ 3GHz\nphysical id : 0\ncore id : 0\n");
        write("loadavg", "0.50 0.25 0.10 2/345 999\n");
        write("uptime", "3600.5 7000.0\n");
        write("net/dev", "Inter-|   Receive\n face |bytes\n  lo: 5 0 0 0 0 0 0 0 5 0\n eth9: 1000 0 0 0 0 0 0 0 400 0\n");
        write("class/net/eth9/operstate", "up\n");
        write("class/net/eth9/speed", "1000\n");
        write("block/sdq/size", "2048\n");
        write("block/sdq/stat", "10 0 100 5 10 0 200 5 0 100 0\n");
        write("block/sdq/queue/rotational", "1\n");
        write("block/loop0/size", "2048\n");
        write("devices/system/cpu/cpu0/cache/index0/level", "1\n");
        write("devices/system/cpu/cpu0/cache/index0/type", "Data\n");
        write("devices/system/cpu/cpu0/cache/index0/size", "32K\n");
        write("devices/system/cpu/cpu0/cache/index0/shared_cpu_list", "0\n");
        write("devices/system/cpu/cpu1/cache/index0/level", "1\n");
        write("devices/system/cpu/cpu1/cache/index0/type", "Data\n");
        write("devices/system/cpu/cpu1/cache/index0/size", "32K\n");
        write("devices/system/cpu/cpu1/cache/index0/shared_cpu_list", "1\n");

        ResourceMonitor monitor(nullptr, root.path(), root.path());
        monitor.refresh();
        const auto find = [&monitor](const QString &id) {
            for (const QVariant &resource : monitor.resources()) {
                if (resource.toMap().value("id") == id)
                    return resource.toMap();
            }
            return QVariantMap();
        };

        const QVariantMap cpu = find("cpu");
        QCOMPARE(cpu.value("model").toString(), QStringLiteral("Test CPU @ 3GHz"));
        QCOMPARE(cpu.value("threads").toInt(), 2);
        QCOMPARE(cpu.value("cores").toInt(), 1);
        QVERIFY(cpu.value("virtualization").toBool());
        QCOMPARE(cpu.value("l1d").toDouble(), 64.0 * 1024);
        QCOMPARE(cpu.value("coreUsage").toList().size(), 2);
        QCOMPARE(cpu.value("threadCount").toInt(), 345);
        QCOMPARE(cpu.value("uptime").toDouble(), 3600.5);

        const QVariantMap memory = find("memory");
        QCOMPARE(memory.value("value").toDouble(), 75.0);
        QCOMPARE(memory.value("swapUsed").toDouble(), 50.0 * 1024);
        QCOMPARE(memory.value("cached").toDouble(), 200.0 * 1024);

        QVERIFY(find("net:lo").isEmpty());
        const QVariantMap network = find("net:eth9");
        QCOMPARE(network.value("received").toDouble(), 1000.0);
        QCOMPARE(network.value("state").toString(), QStringLiteral("up"));
        QCOMPARE(network.value("speed").toDouble(), 1000.0);

        QVERIFY(find("disk:loop0").isEmpty());
        const QVariantMap disk = find("disk:sdq");
        QCOMPARE(disk.value("type").toString(), QStringLiteral("Disque dur"));
        QCOMPARE(disk.value("capacity").toDouble(), 2048.0 * 512);

        // Deuxième lecture : taux, activité et historique
        QTest::qWait(100);
        write("stat", "cpu  150 0 150 750 150 0 0 0 0 0\ncpu0 100 0 100 350 100 0 0 0 0 0\ncpu1 50 0 50 400 50 0 0 0 0 0\n");
        write("net/dev", "Inter-|   Receive\n face |bytes\n eth9: 3000 0 0 0 0 0 0 0 900 0\n");
        write("block/sdq/stat", "20 0 300 15 20 0 400 15 0 999999 0\n");
        monitor.refresh();
        QCOMPARE(find("cpu").value("value").toDouble(), 50.0);
        QCOMPARE(find("cpu").value("history").toList().size(), 2);
        QVERIFY(find("net:eth9").value("receiveRate").toDouble() > 0);
        QCOMPARE(find("disk:sdq").value("value").toDouble(), 100.0);
        QVERIFY(find("disk:sdq").value("readRate").toDouble() > 0);
    }

    void groupsAndSortsProcesses()
    {
        // Un nom bien à lui : le test ne doit viser aucun autre « sleep » de la session
        QTemporaryDir bin;
        const QString program = bin.filePath("nashi-test-sleeper");
        QVERIFY(QFile::link(QStandardPaths::findExecutable("sleep"), program));
        QProcess first, second;
        first.start(program, { "30" });
        second.start(program, { "30" });
        QVERIFY(first.waitForStarted() && second.waitForStarted());

        ProcessModel model;
        model.setGrouped(true);
        model.setFilter("nashi-test-sleeper");
        model.refresh();
        // Le filtre cherche aussi dans la ligne de commande : retrouver la ligne du groupe
        const QString key = QStringLiteral("g:nashi-test-sleeper");
        QModelIndex group;
        for (int i = 0; i < model.count(); ++i) {
            if (model.data(model.index(i), ProcessModel::KeyRole).toString() == key)
                group = model.index(i);
        }
        QVERIFY(group.isValid());
        QVERIFY(model.data(group, ProcessModel::CountRole).toInt() >= 2);
        const int collapsed = model.count();
        model.toggleExpanded(key);
        QVERIFY(model.count() >= collapsed + 2);

        // Suspendre puis reprendre le groupe entier, enfin l'arrêter
        QVERIFY(model.send(key, "stop"));
        QVERIFY(model.send(key, "cont"));
        QVERIFY(model.send(key, "term"));
        QVERIFY(first.waitForFinished() && second.waitForFinished());
        QVERIFY(!model.send("p:1", "term"));
        QVERIFY(!model.send(key, "bogus"));

        model.sortBy("name");
        QVERIFY(!model.sortDescending());
        model.sortBy("name");
        QVERIFY(model.sortDescending());
    }

    void processNameWithParentheses()
    {
        ProcessModel::Process process;
        QVERIFY(ProcessModel::parseStat(
            "42 (a) b (c) S 1 1 1 0 -1 0 0 0 0 0 7 3 0 0 20 0 1 0 999 4096 2 0\n", &process));
        QCOMPARE(process.pid, 42);
        QCOMPARE(process.name, QStringLiteral("a) b (c"));
        QCOMPARE(process.ticks, 10u);
        QCOMPARE(process.startTime, 999u);
        QVERIFY(!ProcessModel::parseStat("garbage", &process));
    }

    void listsAndTerminatesOwnProcess()
    {
        QProcess child;
        child.start("sleep", { "30" });
        QVERIFY(child.waitForStarted());

        ProcessModel model;
        QVERIFY(!model.terminate(int(child.processId()))); // pas encore listé
        model.refresh();
        model.setFilter("sleep");
        QVERIFY(model.count() >= 1);
        QVERIFY(model.terminate(int(child.processId())));
        QVERIFY(child.waitForFinished());
    }
};

QTEST_GUILESS_MAIN(TestMonitor)
#include "tst_monitor.moc"
