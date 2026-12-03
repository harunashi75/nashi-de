#include "eventstore.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class CalendarTest : public QObject
{
    Q_OBJECT

private slots:
    void savesSortsEditsAndRemoves()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("sub/events.json"));
        EventStore store(path);
        QVERIFY(store.save({ { "title", "Dentiste" }, { "date", "2026-12-03" }, { "time", "14:00" } }));
        QVERIFY(store.save({ { "title", "Anniversaire" }, { "date", "2026-12-03" } }));
        QVERIFY(store.save({ { "title", "Fête" }, { "date", "2026-12-24" } }));

        EventStore reread(path);
        QVariantList day = reread.eventsOn("2026-12-03");
        QCOMPARE(day.size(), 2);
        QCOMPARE(day.first().toMap().value("title").toString(), "Anniversaire");
        QCOMPARE(reread.datesInMonth("2026-12"), QStringList({ "2026-12-03", "2026-12-24" }));

        QVariantMap event = day.first().toMap();
        event["date"] = "2027-01-01";
        QVERIFY(reread.save(event));
        QCOMPARE(reread.eventsOn("2026-12-03").size(), 1);
        QVERIFY(reread.remove(event.value("id").toString()));
        QVERIFY(reread.eventsOn("2027-01-01").isEmpty());
    }

    void rejectsInvalidInput()
    {
        QTemporaryDir dir;
        EventStore store(dir.filePath("events.json"));
        QVERIFY(!store.save({ { "title", " " }, { "date", "2026-12-03" } }));
        QVERIFY(!store.save({ { "title", "x" }, { "date", "2026-02-30" } }));
        QVERIFY(!store.save({ { "title", "x" }, { "date", "2026-12-03" }, { "time", "25:00" } }));
        QVERIFY(!QFile::exists(dir.filePath("events.json")));
    }

    void neverOverwritesUnreadableFile()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath("events.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("pas du JSON");
        file.close();

        EventStore store(file.fileName());
        QVERIFY(!store.error().isEmpty());
        QVERIFY(!store.save({ { "title", "x" }, { "date", "2026-12-03" } }));
        QVERIFY(!store.remove("x"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("pas du JSON"));
    }
};

QTEST_GUILESS_MAIN(CalendarTest)
#include "tst_calendar.moc"
