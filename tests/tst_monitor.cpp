#include "processmodel.h"
#include "systemstats.h"

#include <QFile>
#include <QProcess>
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
