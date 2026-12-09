// Prénom du compte et prochain événement de l'accueil.

#include "eventstore.h"
#include "homeinfo.h"

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestHomeInfo : public QObject
{
    Q_OBJECT

private slots:
    void namesTheAccount()
    {
        QCOMPARE(HomeInfo::firstNameFrom(u"Sam Tremblay,,,"_s, u"st"_s), u"Sam"_s);
        QCOMPARE(HomeInfo::firstNameFrom(QString(), u"haru"_s), u"Haru"_s);
    }

    void findsTheNextEvent()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"events.json"_s);
        EventStore store(path);
        const auto add = [&store](const QString &title, const QString &date, const QString &time) {
            QVERIFY(store.save({ { u"title"_s, title }, { u"date"_s, date }, { u"time"_s, time } }));
        };

        HomeInfo info(path);
        const QDateTime now(QDate(2026, 12, 8), QTime(14, 0));
        info.refresh(now);
        QVERIFY(info.nextEvent().isEmpty());

        add(u"Passé"_s, u"2026-12-08"_s, u"09:00"_s);
        add(u"Trop loin"_s, u"2026-12-20"_s, QString());
        info.refresh(now);
        QVERIFY(info.nextEvent().isEmpty());

        add(u"Demain"_s, u"2026-12-09"_s, u"10:00"_s);
        info.refresh(now);
        QCOMPARE(info.nextEvent().value(u"title"_s).toString(), u"Demain"_s);
        QCOMPARE(info.nextEvent().value(u"days"_s).toInt(), 1);

        // L'heure précise d'aujourd'hui passe avant la journée entière
        add(u"Journée"_s, u"2026-12-08"_s, QString());
        add(u"Essai"_s, u"2026-12-08"_s, u"16:10"_s);
        info.refresh(now);
        QCOMPARE(info.nextEvent().value(u"title"_s).toString(), u"Essai"_s);
        QCOMPARE(info.nextEvent().value(u"minutes"_s).toInt(), 130);
    }
};

QTEST_GUILESS_MAIN(TestHomeInfo)
#include "tst_homeinfo.moc"
