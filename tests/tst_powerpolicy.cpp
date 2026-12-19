#include "controls/powerpolicy.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class PowerPolicyTest : public QObject
{
    Q_OBJECT

    static void write(const QString &path, const QByteArray &content)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    static void device(const QTemporaryDir &dir, const QString &name, const QMap<QString, QByteArray> &values)
    {
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            write(dir.filePath(name + QLatin1Char('/') + it.key()), it.value() + '\n');
    }

private slots:
    void sourceWithoutBattery()
    {
        QTemporaryDir dir;
        device(dir, QStringLiteral("ACAD"), {{QStringLiteral("type"), "Mains"}, {QStringLiteral("online"), "0"}});
        QCOMPARE(PowerPolicy::source(dir.path()), QStringLiteral("AC"));
        QCOMPARE(PowerPolicy::source(dir.filePath(QStringLiteral("absent"))), QStringLiteral("AC"));
    }

    void sourceFollowsMains()
    {
        QTemporaryDir dir;
        device(dir, QStringLiteral("BAT0"), {{QStringLiteral("type"), "Battery"}, {QStringLiteral("capacity"), "55"},
            {QStringLiteral("status"), "Not charging"}});
        device(dir, QStringLiteral("ACAD"), {{QStringLiteral("type"), "Mains"}, {QStringLiteral("online"), "1"}});
        QCOMPARE(PowerPolicy::source(dir.path()), QStringLiteral("AC"));

        write(dir.filePath(QStringLiteral("ACAD/online")), "0\n");
        QCOMPARE(PowerPolicy::source(dir.path()), QStringLiteral("Battery"));

        write(dir.filePath(QStringLiteral("BAT0/capacity")), "8\n");
        QCOMPARE(PowerPolicy::source(dir.path()), QStringLiteral("LowBattery"));
        QCOMPARE(PowerPolicy::source(dir.path(), 5), QStringLiteral("Battery"));
    }

    void sourceWithoutMainsUsesStatus()
    {
        QTemporaryDir dir;
        device(dir, QStringLiteral("BAT1"), {{QStringLiteral("type"), "Battery"}, {QStringLiteral("capacity"), "70"},
            {QStringLiteral("status"), "Discharging"}});
        // La batterie d'une souris ne compte pas
        device(dir, QStringLiteral("hidpp_battery_0"), {{QStringLiteral("type"), "Battery"},
            {QStringLiteral("scope"), "Device"}, {QStringLiteral("capacity"), "3"}, {QStringLiteral("status"), "Discharging"}});
        QCOMPARE(PowerPolicy::source(dir.path()), QStringLiteral("Battery"));

        write(dir.filePath(QStringLiteral("BAT1/status")), "Charging\n");
        QCOMPARE(PowerPolicy::source(dir.path()), QStringLiteral("AC"));
    }

    void defaultsWithoutConfig()
    {
        QTemporaryDir dir;
        const QString config = dir.filePath(QStringLiteral("powerdevilrc"));

        const auto ac = PowerPolicy::policy(config, QStringLiteral("AC"));
        QCOMPARE(ac.displayOffSeconds, 600);
        QCOMPARE(ac.idleAction, int(PowerPolicy::None));
        QCOMPARE(ac.idleActionSeconds, 0);

        const auto battery = PowerPolicy::policy(config, QStringLiteral("Battery"));
        QCOMPARE(battery.displayOffSeconds, 300);
        QCOMPARE(battery.idleAction, int(PowerPolicy::Sleep));
        QCOMPARE(battery.idleActionSeconds, 900);

        QCOMPARE(PowerPolicy::lowBatteryPercent(config), 10);
    }

    void readsPowerDevilSettings()
    {
        QTemporaryDir dir;
        const QString config = dir.filePath(QStringLiteral("powerdevilrc"));
        write(config,
            "[AC][Display]\nTurnOffDisplayWhenIdle=false\n\n"
            "[AC][SuspendAndShutdown]\nAutoSuspendAction=1\n\n"
            "[AC][Performance]\nPowerProfile=performance\n\n"
            "[Battery][Display]\nTurnOffDisplayIdleTimeoutSec=120\n\n"
            "[Battery][SuspendAndShutdown]\nAutoSuspendAction=0\nAutoSuspendIdleTimeoutSec=60\n\n"
            "[LowBattery][SuspendAndShutdown]\nAutoSuspendAction=2\nAutoSuspendIdleTimeoutSec=240\n\n"
            "[BatteryManagement]\nBatteryLowLevel=15\n");

        const auto ac = PowerPolicy::policy(config, QStringLiteral("AC"));
        QCOMPARE(ac.displayOffSeconds, 0);
        QCOMPARE(ac.idleAction, int(PowerPolicy::Sleep));
        QCOMPARE(ac.idleActionSeconds, 1800);  // délai par défaut de Nashi
        QCOMPARE(ac.performance, QStringLiteral("performance"));

        const auto battery = PowerPolicy::policy(config, QStringLiteral("Battery"));
        QCOMPARE(battery.displayOffSeconds, 120);
        QCOMPARE(battery.idleAction, int(PowerPolicy::None));
        QCOMPARE(battery.idleActionSeconds, 0);

        const auto low = PowerPolicy::policy(config, QStringLiteral("LowBattery"));
        QCOMPARE(low.idleAction, int(PowerPolicy::Hibernate));
        QCOMPARE(low.idleActionSeconds, 240);

        QCOMPARE(PowerPolicy::lowBatteryPercent(config), 15);
    }

    void powerDevilFromSession()
    {
        qputenv("NASHI_POWERDEVIL", "");
        QVERIFY(!PowerPolicy::powerDevilInstalled());
        qputenv("NASHI_POWERDEVIL", "/bin/sh");
        QVERIFY(PowerPolicy::powerDevilInstalled());
        qputenv("NASHI_POWERDEVIL", "/nulle/part/org_kde_powerdevil");
        QVERIFY(!PowerPolicy::powerDevilInstalled());
        qunsetenv("NASHI_POWERDEVIL");
    }
};

QTEST_GUILESS_MAIN(PowerPolicyTest)
#include "tst_powerpolicy.moc"
