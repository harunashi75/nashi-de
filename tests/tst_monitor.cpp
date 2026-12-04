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
