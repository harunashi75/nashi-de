#include "eventstore.h"
#include "icsimport.h"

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

    // Répétitions, exception déplacée, journées entières, fuseau ; puis le
    // même fichier une seconde fois
    void importsIcs()
    {
        qputenv("TZ", "UTC");
        QTemporaryDir dir;
        const auto write = [&dir](const QByteArray &body) {
            QFile file(dir.filePath("agenda.ics"));
            if (file.open(QIODevice::WriteOnly))
                file.write("BEGIN:VCALENDAR\r\nVERSION:2.0\r\n" + body + "END:VCALENDAR\r\n");
            return QUrl::fromLocalFile(file.fileName());
        };
        const QByteArray meeting =
            "BEGIN:VEVENT\r\nUID:weekly\r\nSUMMARY:Point\r\nDTSTART:20261207T090000Z\r\n"
            "RRULE:FREQ=WEEKLY;COUNT=3\r\nEXDATE:20261221T090000Z\r\nEND:VEVENT\r\n"
            "BEGIN:VEVENT\r\nUID:weekly\r\nSUMMARY:Point déplacé\r\nRECURRENCE-ID:20261214T090000Z\r\n"
            "DTSTART:20261215T100000Z\r\nEND:VEVENT\r\n";
        const QByteArray others =
            "BEGIN:VEVENT\r\nUID:trip\r\nSUMMARY:Voyage\r\nDTSTART;VALUE=DATE:20261224\r\n"
            "DTEND;VALUE=DATE:20261226\r\nLOCATION:Lyon\r\nEND:VEVENT\r\n"
            "BEGIN:VEVENT\r\nUID:off\r\nSUMMARY:Annulé\r\nSTATUS:CANCELLED\r\n"
            "DTSTART:20261216T090000Z\r\nEND:VEVENT\r\n";

        EventStore store(dir.filePath("events.json"));
        QVERIFY(store.save({ { "title", "À moi" }, { "date", "2026-12-07" } }));
        IcsImport importer(&store);
        const QDate today(2026, 12, 14);

        QVariantMap found = importer.read(write(meeting + others), today);
        QCOMPARE(found.value("error").toString(), QString());
        QCOMPARE(found.value("count").toInt(), 4);
        QCOMPARE(found.value("first").toString(), "2026-12-07");
        // Rien n'est écrit avant la validation
        QCOMPARE(store.eventsOn("2026-12-24").size(), 0);
        QVERIFY(importer.apply());

        QCOMPARE(store.eventsOn("2026-12-07").size(), 2);
        QCOMPARE(store.eventsOn("2026-12-14").size(), 0);
        const QVariantMap moved = store.eventsOn("2026-12-15").value(0).toMap();
        QCOMPARE(moved.value("title").toString(), "Point déplacé");
        QCOMPARE(moved.value("time").toString(), "10:00");
        QCOMPARE(store.eventsOn("2026-12-16").size(), 0);
        QCOMPARE(store.eventsOn("2026-12-21").size(), 0);
        QCOMPARE(store.eventsOn("2026-12-24").value(0).toMap().value("note").toString(), "Lyon");
        QCOMPARE(store.eventsOn("2026-12-25").size(), 1);
        QCOMPARE(store.eventsOn("2026-12-26").size(), 0);

        // Couleur changée ici : gardée ; occurrence disparue : retirée
        QVariantMap trip = store.eventsOn("2026-12-24").value(0).toMap();
        trip.insert("color", "#8bcba4");
        QVERIFY(store.save(trip));
        importer.read(write("BEGIN:VEVENT\r\nUID:weekly\r\nSUMMARY:Point\r\n"
                            "DTSTART:20261207T090000Z\r\nEND:VEVENT\r\n" + others), today);
        QVERIFY(importer.apply());
        QCOMPARE(store.eventsOn("2026-12-07").size(), 2);
        QCOMPARE(store.eventsOn("2026-12-15").size(), 0);
        QCOMPARE(store.eventsOn("2026-12-24").size(), 1);
        QCOMPARE(store.eventsOn("2026-12-24").value(0).toMap().value("color").toString(), "#8bcba4");

        QVERIFY(!importer.read(write(""), today).value("error").toString().isEmpty());
        QVERIFY(!importer.apply());
    }
};

QTEST_GUILESS_MAIN(CalendarTest)
#include "tst_calendar.moc"
