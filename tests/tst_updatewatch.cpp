#include "updatewatch.h"

#include <QSettings>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class UpdateWatchTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"NashiTest"_s);
        QCoreApplication::setApplicationName(u"updatewatch"_s);
        QSettings().clear();
    }

    void onceADay()
    {
        const QDateTime now = QDateTime::currentDateTimeUtc();
        QVERIFY(UpdateWatch::due({}, now));
        QVERIFY(!UpdateWatch::due(now.addSecs(-3600), now));
        QVERIFY(UpdateWatch::due(now.addDays(-1), now));
        // L'horloge a reculé
        QVERIFY(UpdateWatch::due(now.addDays(3), now));
    }

    void onlyWithANetworkAndUntilItWorks()
    {
        bool online = false;
        bool works = false;
        int checks = 0;
        UpdateWatch watch([&](const auto &done) { ++checks; done(works); }, [&] { return online; });
        watch.look();
        QCOMPARE(checks, 0);
        online = true;
        watch.look();
        QCOMPARE(checks, 1);
        // Les dépôts n'ont pas répondu : la prochaine fois recommence
        works = true;
        watch.look();
        QCOMPARE(checks, 2);
        watch.look();
        QCOMPARE(checks, 2);
        QSettings().clear();
    }
};

QTEST_GUILESS_MAIN(UpdateWatchTest)
#include "tst_updatewatch.moc"
