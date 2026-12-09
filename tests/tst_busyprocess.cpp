// Processus le plus gourmand : protections et lecture d'un faux /proc.

#include "controls/busyprocess.h"

#include <QCoreApplication>
#include <QTest>

class TestBusyProcess : public QObject
{
    Q_OBJECT

private slots:
    void protectsTheDesktop()
    {
        QVERIFY(BusyProcess::isProtected(QStringLiteral("kwin_wayland"), 100));
        QVERIFY(BusyProcess::isProtected(QStringLiteral("nashi-desktop"), 101));
        QVERIFY(BusyProcess::isProtected(QStringLiteral("pipewire"), 102));
        QVERIFY(BusyProcess::isProtected(QStringLiteral("firefox"), int(QCoreApplication::applicationPid())));
        QVERIFY(!BusyProcess::isProtected(QStringLiteral("firefox"), 103));
        QVERIFY(!BusyProcess::isProtected(QStringLiteral("cc1plus"), 104));
    }

    void startsEmptyAndRefusesWhenIdle()
    {
        BusyProcess busy;
        QVERIFY(busy.name().isEmpty());
        QVERIFY(!busy.active());
        QVERIFY(!busy.canTerminate());
        QVERIFY(!busy.terminate());
    }

    void measuresTheRealMachine()
    {
        BusyProcess busy;
        busy.setActive(true);
        QVERIFY(busy.active());
        QTRY_VERIFY_WITH_TIMEOUT(!busy.name().isEmpty(), 6000);
        QVERIFY(busy.pid() > 0);
        QVERIFY(busy.cpu() >= 0);
        busy.setActive(false);
        QVERIFY(busy.name().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestBusyProcess)
#include "tst_busyprocess.moc"
