// « la machine » et ses détails (MachineCapabilities), mesurés dans un faux
// /proc et un faux /sys ; les programmes viennent du vrai /proc.
#include "controls/busyprocess.h"
#include "machinecapabilities.h"
#include "resourcemonitor.h"

#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

using namespace Qt::StringLiterals;

namespace {

// Le texte d'une partie, et les lignes de sa liste
QString text(const QVariantList &parts, int index = 0)
{
    return parts.value(index).toMap().value(u"text"_s).toString();
}

QVariantList rows(const QVariantList &parts)
{
    for (const QVariant &part : parts) {
        if (part.toMap().value(u"type"_s) == "list"_L1)
            return part.toMap().value(u"items"_s).toList();
    }
    return {};
}

QVariantMap row(const QVariantList &parts, const QString &title)
{
    for (const QVariant &entry : rows(parts)) {
        if (entry.toMap().value(u"title"_s).toString().startsWith(title))
            return entry.toMap();
    }
    return {};
}

}

class TestMachine : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    void write(const QString &name, const QByteArray &content)
    {
        QVERIFY(QDir(m_root.path()).mkpath(QFileInfo(name).path()));
        QFile file(m_root.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

private slots:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        write("stat", "cpu  100 0 100 700 100 0 0 0 0 0\ncpu0 100 0 100 700 100 0 0 0 0 0\n");
        write("meminfo", "MemTotal: 16000000 kB\nMemAvailable: 9600000 kB\nCached: 2000000 kB\n"
                         "SwapTotal: 4000000 kB\nSwapFree: 3000000 kB\n");
        write("cpuinfo", "processor : 0\nmodel name : Test CPU\nphysical id : 0\ncore id : 0\n");
        write("loadavg", "0.50 0.25 0.10 2/345 999\n");
        write("uptime", "7260.0 7000.0\n");
        write("net/dev", "Inter-|   Receive\n face |bytes\n eth9: 1000 0 0 0 0 0 0 0 400 0\n virbr0: 5 0 0 0 0 0 0 0 5 0\n");
        write("class/net/eth9/operstate", "up\n");
        write("class/net/eth9/device/uevent", "\n");
        write("class/net/virbr0/operstate", "up\n");
        write("block/sdq/size", "2048\n");
        write("block/sdq/stat", "10 0 100 5 10 0 200 5 0 100 0\n");
        write("block/sdq/device/model", "Disque Test\n");
        write("class/drm/card0/device/gpu_busy_percent", "37\n");
        write("class/drm/card0/device/hwmon/hwmon3/temp1_input", "52000\n");
    }

    void measuresBeforeSpeaking()
    {
        ResourceMonitor monitor(nullptr, m_root.path(), m_root.path(), m_root.filePath("none"));
        BusyProcess busy(nullptr, m_root.path());
        MachineCapabilities machine({ &busy, &monitor });
        QCOMPARE(text(machine.parts(u"machine"_s)), u"je mesure…"_s);
        QCOMPARE(text(machine.parts(u"processeur"_s)), u"je mesure…"_s);
        QVERIFY(machine.parts(u"volume"_s).isEmpty());
    }

    void overviewOpensEachDetail()
    {
        ResourceMonitor monitor(nullptr, m_root.path(), m_root.path(), m_root.filePath("none"));
        BusyProcess busy(nullptr, m_root.path());
        MachineCapabilities machine({ &busy, &monitor });
        monitor.refresh();
        QTest::qWait(100);
        // 10 % du processeur occupé : la machine est calme
        write("stat", "cpu  110 0 110 880 100 0 0 0 0 0\ncpu0 110 0 110 880 100 0 0 0 0 0\n");
        write("net/dev", "Inter-|   Receive\n face |bytes\n eth9: 900000 0 0 0 0 0 0 0 400 0\n virbr0: 5 0 0 0 0 0 0 0 5 0\n");
        monitor.refresh();

        const QVariantList overview = machine.parts(u"machine"_s);
        QCOMPARE(text(overview), u"calme"_s);
        QCOMPARE(row(overview, u"processeur"_s).value(u"info"_s).toString(), u"10 %"_s);
        QCOMPARE(row(overview, u"mémoire"_s).value(u"info"_s).toString(), u"6,1 sur 15 Go"_s);
        QCOMPARE(row(overview, u"GPU"_s).value(u"info"_s).toString(), u"37 %"_s);
        QCOMPARE(row(overview, u"disques"_s).value(u"info"_s).toString(), u"au repos"_s);
        QVERIFY(row(overview, u"réseau"_s).value(u"info"_s).toString().startsWith(u"↓ "_s));
        QCOMPARE(row(overview, u"température"_s).value(u"info"_s).toString(), u"52 °C"_s);
        // Chaque ligne ouvre son contrôle
        QCOMPARE(row(overview, u"GPU"_s).value(u"kind"_s).toString(), u"control"_s);
        QCOMPARE(row(overview, u"GPU"_s).value(u"value"_s).toString(), u"gpu"_s);
        QCOMPARE(row(overview, u"réseau"_s).value(u"value"_s).toString(), u"débit"_s);

        const QVariantList processor = machine.parts(u"processeur"_s);
        QCOMPARE(text(processor), u"10 %"_s);
        QCOMPARE(row(processor, u"modèle"_s).value(u"info"_s).toString(), u"Test CPU"_s);
        QCOMPARE(row(processor, u"charge"_s).value(u"info"_s).toString(), u"0,50 · 0,25 · 0,10"_s);
        QCOMPARE(row(processor, u"allumée depuis"_s).value(u"info"_s).toString(), u"2 h 01"_s);

        const QVariantList memory = machine.parts(u"mémoire"_s);
        QCOMPARE(text(memory), u"6,1 sur 15 Go"_s);
        QCOMPARE(row(memory, u"échange"_s).value(u"info"_s).toString(), u"1,0 sur 3,8 Go"_s);

        QCOMPARE(text(machine.parts(u"gpu"_s)), u"37 %"_s);
        QCOMPARE(row(machine.parts(u"disques"_s), u"Disque Test"_s).value(u"info"_s).toString(), u"au repos"_s);

        // Le pont des machines virtuelles n'est pas une connexion
        const QVariantList network = machine.parts(u"débit"_s);
        QCOMPARE(rows(network).size(), 1);
        QVERIFY(row(network, u"Ethernet (eth9)"_s).value(u"info"_s).toString().startsWith(u"↓ "_s));
    }

    void withoutGpuSaysSo()
    {
        QTemporaryDir root;
        QFile stat(root.filePath("stat"));
        QVERIFY(stat.open(QIODevice::WriteOnly));
        stat.write("cpu  100 0 100 700 100 0 0 0 0 0\n");
        stat.close();
        ResourceMonitor monitor(nullptr, root.path(), root.path(), root.filePath("none"));
        BusyProcess busy(nullptr, root.path());
        MachineCapabilities machine({ &busy, &monitor });
        monitor.refresh();
        QCOMPARE(text(machine.parts(u"gpu"_s)), u"non mesurable"_s);
        QVERIFY(row(machine.parts(u"machine"_s), u"GPU"_s).isEmpty());
    }

    void sizes()
    {
        QCOMPARE(MachineCapabilities::size(340.0 * 1024 * 1024), u"340 Mo"_s);
        QCOMPARE(MachineCapabilities::size(1.5 * 1024 * 1024 * 1024), u"1,5 Go"_s);
        QCOMPARE(MachineCapabilities::rate(12 * 1024), u"12 ko/s"_s);
        QCOMPARE(MachineCapabilities::portion(6.1 * 1024 * 1024 * 1024, 16.0 * 1024 * 1024 * 1024), u"6,1 sur 16 Go"_s);
        QCOMPARE(MachineCapabilities::portion(200.0 * 1024 * 1024, 512.0 * 1024 * 1024), u"200 sur 512 Mo"_s);
    }

    void programsAndTheirEnd()
    {
        // Un nom bien à lui : le test ne doit viser aucun autre programme de la session
        QTemporaryDir bin;
        const QString program = bin.filePath("nashi-test-heavy");
        QVERIFY(QFile::link(QStandardPaths::findExecutable("sleep"), program));
        QProcess first, second;
        first.start(program, { "30" });
        second.start(program, { "30" });
        QVERIFY(first.waitForStarted() && second.waitForStarted());

        BusyProcess busy;
        busy.setActive(true);
        QTRY_VERIFY_WITH_TIMEOUT([&busy] {
            for (const QVariant &entry : busy.programs(500)) {
                if (entry.toMap().value(u"name"_s) == "nashi-test-heavy"_L1)
                    return entry.toMap().value(u"count"_s).toInt() == 2;
            }
            return false;
        }(), 5000);

        // Ce dont la session dépend ne s'arrête pas d'ici
        QVERIFY(!busy.terminate(u"g:kwin_wayland"_s));
        QVERIFY(!busy.terminate(u"nashi-test-heavy"_s));

        QVERIFY(busy.terminate(u"g:nashi-test-heavy"_s));
        QVERIFY(first.waitForFinished(3000));
        QVERIFY(second.waitForFinished(3000));
    }
};

QTEST_GUILESS_MAIN(TestMachine)
#include "tst_machine.moc"
