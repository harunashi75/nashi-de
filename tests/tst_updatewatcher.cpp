// Lecture de la sortie de checkupdates.

#include "services/updatewatcher.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestUpdateWatcher : public QObject
{
    Q_OBJECT

private slots:
    void countsPackages()
    {
        const QByteArray list = "linux 7.3.6.arch1-1 -> 7.3.7.arch1-1\nqt6-base 6.11.0-1 -> 6.11.1-1\n";
        QCOMPARE(UpdateWatcher::countFrom(0, list), 2);
        // Code 2 : à jour
        QCOMPARE(UpdateWatcher::countFrom(2, QByteArray()), 0);
        // Autre code : échec
        QCOMPARE(UpdateWatcher::countFrom(1, list), -1);
        // Format inconnu
        QCOMPARE(UpdateWatcher::countFrom(0, "n'importe quoi\n"), -1);
        QCOMPARE(UpdateWatcher::countFrom(0, QByteArray()), 0);
    }

    void runsTheProgram()
    {
        QTemporaryDir dir;
        QFile script(dir.filePath(u"checkupdates"_s));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\necho 'a 1 -> 2'\necho 'b 1 -> 2'\necho 'c 1 -> 2'\n");
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);

        UpdateWatcher watcher(nullptr, script.fileName());
        QCOMPARE(watcher.count(), -1);
        QSignalSpy spy(&watcher, &UpdateWatcher::countChanged);
        watcher.check();
        QVERIFY(spy.wait(5000));
        QCOMPARE(watcher.count(), 3);
    }

    void checksAgainAfterPacman()
    {
        QTemporaryDir dir;
        QTemporaryDir database;
        QFile script(dir.filePath(u"checkupdates"_s));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nexit 2\n");
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);

        UpdateWatcher watcher(nullptr, script.fileName());
        watcher.watchDatabase(database.path(), 100);
        QSignalSpy spy(&watcher, &UpdateWatcher::countChanged);

        QFile lock(database.filePath(u"db.lck"_s));
        QVERIFY(lock.open(QIODevice::WriteOnly));
        lock.close();
        // Pacman travaille : rien tant que le verrou est là
        QTest::qWait(400);
        QCOMPARE(spy.count(), 0);

        QVERIFY(lock.remove());
        QVERIFY(spy.wait(5000));
        QCOMPARE(watcher.count(), 0);
    }

    void doesNothingWithoutTheProgram()
    {
        UpdateWatcher watcher(nullptr, u"/nulle/part/checkupdates"_s);
        watcher.check();
        QTest::qWait(200);
        QCOMPARE(watcher.count(), -1);
    }
};

QTEST_GUILESS_MAIN(TestUpdateWatcher)
#include "tst_updatewatcher.moc"
