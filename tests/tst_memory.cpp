// La mémoire : les périodes dites en mots, ce qui est retenu, retrouvé,
// oublié, et ses demandes dans Nashi Core

#include "intentengine.h"
#include "memory.h"
#include "nashicore.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

class TestMemory : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    // Jeudi 10 décembre 2026, 15 h 30
    QDateTime m_now { QDate(2026, 12, 10), QTime(15, 30) };
    QList<Activities::Item> m_items;
    QString m_activity;
    QString m_file;
    QString m_folder;

    Memory::Sources sources()
    {
        return {
            .items = [this] { return m_items; },
            .activity = [this] { return m_activity; },
            .appName = [](const QString &id) { return id == u"firefox"_s ? u"Firefox"_s : id; },
            .now = [this] { return m_now; },
        };
    }

    QString path() const { return m_dir.filePath(u"memory.json"_s); }

private slots:
    void init()
    {
        QFile::remove(path());
        m_now = QDateTime(QDate(2026, 12, 10), QTime(15, 30));
        m_activity.clear();
        m_folder = m_dir.path();
        m_file = m_dir.filePath(u"rapport.pdf"_s);
        QFile file(m_file);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        m_items = {
            { u"app"_s, u"org.nashi.PDF"_s, {}, u"/usr/bin/nashi-pdf"_s, { m_file }, {} },
            { u"app"_s, u"org.nashi.Terminal"_s, {}, u"/usr/bin/nashi-terminal"_s, { u"--workdir"_s, m_folder }, {} },
            { u"app"_s, u"firefox"_s, {}, {}, {}, {} },
            { u"web"_s, u"org.nashi.Web"_s, u"Qt Documentation"_s, {}, {}, u"https://doc.qt.io/"_s },
        };
    }

    void spans_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QDateTime>("from");
        QTest::addColumn<QDateTime>("to");
        QTest::addColumn<QString>("rest");

        const QDate today(2026, 12, 10); // un jeudi
        const auto at = [](const QDate &date, int hour) { return QDateTime(date, QTime(hour, 0)); };
        QTest::newRow("hier") << u"hier"_s << at(today.addDays(-1), 0) << at(today, 0) << QString();
        QTest::newRow("mardi après-midi") << u"mardi après-midi"_s << at(today.addDays(-2), 12) << at(today.addDays(-2), 18) << QString();
        QTest::newRow("jeudi : aujourd'hui") << u"jeudi"_s << at(today, 0) << at(today.addDays(1), 0) << QString();
        QTest::newRow("vendredi dernier") << u"vendredi"_s << at(today.addDays(-6), 0) << at(today.addDays(-5), 0) << QString();
        QTest::newRow("ce matin") << u"ce matin"_s << at(today, 5) << at(today, 12) << QString();
        QTest::newRow("hier soir") << u"d'hier soir"_s << at(today.addDays(-1), 18) << at(today, 0) << QString();
        QTest::newRow("avant-hier") << u"avant-hier"_s << at(today.addDays(-2), 0) << at(today.addDays(-1), 0) << QString();
        QTest::newRow("semaine dernière") << u"la semaine dernière"_s << at(QDate(2026, 11, 30), 0) << at(QDate(2026, 12, 7), 0) << QString();
        QTest::newRow("dernière heure") << u"la dernière heure"_s << QDateTime(today, QTime(14, 30)) << QDateTime(today, QTime(15, 30, 1)) << QString();
        QTest::newRow("il y a 2 jours") << u"il y a 2 jours"_s << at(today.addDays(-2), 0) << at(today.addDays(-1), 0) << QString();
        QTest::newRow("dans une phrase") << u"le pdf de mardi"_s << at(today.addDays(-2), 0) << at(today.addDays(-1), 0) << u"le pdf"_s;
        QTest::newRow("anglais") << u"yesterday afternoon"_s << at(today.addDays(-1), 12) << at(today.addDays(-1), 18) << QString();
        QTest::newRow("anglais jour") << u"the pdf from tuesday"_s << at(today.addDays(-2), 0) << at(today.addDays(-1), 0) << u"the pdf"_s;
        QTest::newRow("last 3 hours") << u"the last 3 hours"_s << QDateTime(today, QTime(12, 30)) << QDateTime(today, QTime(15, 30, 1)) << QString();
    }

    void spans()
    {
        QFETCH(QString, text);
        QFETCH(QDateTime, from);
        QFETCH(QDateTime, to);
        QFETCH(QString, rest);
        Memory::Span span;
        QString left;
        QVERIFY(Memory::parseSpan(text, m_now, &span, &left));
        QCOMPARE(span.from, from);
        QCOMPARE(span.to, to);
        QCOMPARE(left, rest);
    }

    void notASpan()
    {
        QVERIFY(!Memory::parseSpan(u"le rapport"_s, m_now, nullptr));
        // « hier » dans un mot n'en est pas un
        QVERIFY(!Memory::parseSpan(u"fichier"_s, m_now, nullptr));
        QVERIFY(!Memory::parseSpan(u"la hiérarchie"_s, m_now, nullptr));
        QVERIFY(Memory::parseSpan(u"hier, vers midi ?"_s, m_now, nullptr));
    }

    void remembersWhatIsOpen()
    {
        m_activity = u"Thèse"_s;
        Memory memory(path(), sources());
        memory.sample();
        // L'activité, le fichier, le dossier du terminal, l'app, la page
        QCOMPARE(memory.entries().size(), 5);
        QCOMPARE(memory.entries().at(0).kind, u"activity"_s);
        QCOMPARE(memory.entries().at(1).kind, u"file"_s);
        QCOMPARE(memory.entries().at(1).target, m_file);
        QCOMPARE(memory.entries().at(1).activity, u"Thèse"_s);
        QCOMPARE(memory.entries().at(2).kind, u"folder"_s);
        QCOMPARE(memory.entries().at(3).title, u"Firefox"_s);
        QCOMPARE(memory.entries().at(4).target, u"https://doc.qt.io/"_s);

        // Toujours ouvert dix minutes après : la même chose, plus longue
        m_now = m_now.addSecs(600);
        memory.sample();
        QCOMPARE(memory.entries().size(), 5);
        QCOMPARE(memory.entries().at(1).last, m_now);

        // Rouvert le lendemain : une nouvelle fois
        m_now = m_now.addDays(1);
        memory.sample();
        QCOMPARE(memory.entries().size(), 10);
    }

    void keepsItsWord()
    {
        {
            Memory memory(path(), sources());
            memory.sample();
            memory.setPaused(true);
            m_now = m_now.addDays(1);
            memory.sample();
            memory.record(u"download"_s, u"arch.iso"_s, u"/tmp/arch.iso"_s);
            // En pause : rien de plus
            QCOMPARE(memory.entries().size(), 4);
        }
        // Relue : toujours en pause, avec ce qu'elle avait
        Memory again(path(), sources());
        QVERIFY(again.paused());
        QCOMPARE(again.entries().size(), 4);
        QCOMPARE(QFile(path()).permissions() & (QFile::ReadOther | QFile::ReadGroup), QFile::Permissions());

        // Après 90 jours, c'est oublié
        m_now = m_now.addDays(Memory::KeepDays + 1);
        Memory later(path(), sources());
        QVERIFY(later.entries().isEmpty());
    }

    void findsAndForgets()
    {
        Memory memory(path(), sources());
        // Mardi après-midi
        m_now = QDateTime(QDate(2026, 12, 8), QTime(14, 0));
        memory.sample();
        // Aujourd'hui, seulement Firefox
        m_now = QDateTime(QDate(2026, 12, 10), QTime(15, 0));
        m_items = { { u"app"_s, u"firefox"_s, {}, {}, {}, {} } };
        memory.sample();

        QCOMPARE(memory.find(u"rapport"_s).size(), 1);
        QCOMPARE(memory.find(u"pdf"_s).first().target, m_file);
        QCOMPARE(memory.during(QDateTime(QDate(2026, 12, 8), QTime(12, 0)), QDateTime(QDate(2026, 12, 8), QTime(18, 0))).size(), 4);
        QCOMPARE(memory.find(u"firefox"_s).first().first.date(), QDate(2026, 12, 10));

        QCOMPARE(memory.forget(QDateTime(QDate(2026, 12, 10), QTime(0, 0)), QDateTime(QDate(2026, 12, 11), QTime(0, 0))), 1);
        QCOMPARE(memory.entries().size(), 4);
        memory.forget();
        QVERIFY(memory.entries().isEmpty());
    }

    void coreRequests()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        Memory memory(path(), sources());
        memory.registerIn(core);
        m_now = QDateTime(QDate(2026, 12, 8), QTime(14, 0));
        memory.sample();
        m_now = QDateTime(QDate(2026, 12, 10), QTime(15, 30));

        // « qu'est-ce que je faisais mardi après-midi » : une ligne par chose
        QVariantList rows = core.answers(u"memory.when"_s, u"mardi après-midi"_s);
        QCOMPARE(rows.size(), 4);
        QCOMPARE(rows.first().toMap().value(u"kind"_s).toString(), u"file.path"_s);
        QVERIFY(rows.first().toMap().value(u"subtitle"_s).toString().startsWith(u"14:00"_s));
        // Rien hier
        rows = core.answers(u"memory.when"_s, u"hier"_s);
        QCOMPARE(rows.size(), 1);
        QVERIFY(rows.first().toMap().value(u"kind"_s).toString().isEmpty());

        // « retrouve le pdf de mardi » : le fichier, qui se rouvre
        rows = core.answers(u"memory.find"_s, u"le pdf de mardi"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"value"_s).toString(), m_file);
        rows = core.answers(u"memory.find"_s, u"la page de mardi"_s);
        QCOMPARE(rows.first().toMap().value(u"kind"_s).toString(), u"web.open"_s);

        // Oublier demande un oui
        QVERIFY(core.request(u"memory.forget"_s, u"mardi"_s).value(u"confirm"_s).toBool());
        QCOMPARE(memory.entries().size(), 4);
        core.request(u"memory.forget"_s, u"mardi"_s, true);
        QVERIFY(memory.entries().isEmpty());

        core.request(u"memory.pause"_s, {});
        QVERIFY(memory.paused());
        core.request(u"memory.resume"_s, {});
        QVERIFY(!memory.paused());
        // Reprendre retient tout de suite ce qui est ouvert
        QCOMPARE(memory.entries().size(), 4);
    }
};

QTEST_GUILESS_MAIN(TestMemory)
#include "tst_memory.moc"
