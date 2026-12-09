// Prénom, prochain événement et téléchargements de l'accueil.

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

    void followsDownloads()
    {
        QCOMPARE(HomeInfo::downloadName(u"nashi.Ab3dEf9h.iso.part"_s), u"nashi.iso"_s);
        QCOMPARE(HomeInfo::downloadName(u"film.mkv.part"_s), u"film.mkv"_s);
        QCOMPARE(HomeInfo::downloadName(u"photo.jpg.crdownload"_s), u"photo.jpg"_s);
        QVERIFY(HomeInfo::downloadName(u"rapport.pdf"_s).isEmpty());

        QTemporaryDir dir;
        HomeInfo info(dir.filePath(u"events.json"_s), dir.path());
        QVERIFY(info.downloads().isEmpty());

        QFile file(dir.filePath(u"arch.iso.part"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("1234");
        file.close();
        info.scanDownloads(QDateTime::currentDateTime());
        QCOMPARE(info.downloads().size(), 1);
        QCOMPARE(info.downloads().first().toMap().value(u"bytes"_s).toInt(), 4);

        // Plus rien n'arrive : il n'est plus « en cours »
        info.scanDownloads(QDateTime::currentDateTime().addSecs(60));
        QVERIFY(info.downloads().isEmpty());
    }

    void findsTheNextEvent()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"events.json"_s);
        EventStore store(path);
        const auto add = [&store](const QString &title, const QString &date, const QString &time) {
            QVERIFY(store.save({ { u"title"_s, title }, { u"date"_s, date }, { u"time"_s, time } }));
        };

        HomeInfo info(path, dir.path());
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
