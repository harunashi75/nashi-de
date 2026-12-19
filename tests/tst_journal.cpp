// Le journal de confiance : ce qui est écrit (et ce qui ne l'est pas), qui
// l'a fait et pourquoi, défaire une ligne, les refus, la période demandée

#include "intentengine.h"
#include "journal.h"
#include "nashicore.h"
#include "permissions.h"
#include "permissionstore.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

class TestJournal : public QObject
{
    Q_OBJECT

    IntentEngine m_engine;
    QTemporaryDir m_dir;
    // Jeudi 10 décembre 2026, 15 h 30
    QDateTime m_now { QDate(2026, 12, 10), QTime(15, 30) };
    int m_volume = 30;
    QStringList m_done;

    QString path() const { return m_dir.filePath(u"journal.json"_s); }

    void fill(NashiCore &core)
    {
        Capability audio;
        audio.id = u"audio"_s;
        audio.kinds = { u"volume"_s };
        audio.run = [this](const Intent &intent) {
            const int before = m_volume;
            m_volume = intent.value.toInt();
            ActionResult result { u"Volume à %1 %."_s.arg(m_volume) };
            result.undoKind = u"volume"_s;
            result.undoValue = QString::number(before);
            return result;
        };
        core.add(audio);
        Capability other;
        other.id = u"other"_s;
        other.kinds = { u"time"_s, u"app.open"_s, u"note.add"_s, u"object.note"_s, u"app.close"_s };
        other.sensitive = { u"app.close"_s };
        other.run = [this, &core](const Intent &intent) {
            m_done.append(intent.kind);
            // « note ça » fait une note : une seule ligne au journal
            if (intent.kind == u"object.note"_s)
                return core.execute({ u"note.add"_s, intent.value }, true);
            return ActionResult { u"fait "_s + intent.kind };
        };
        core.add(other);
    }

private slots:
    void initTestCase()
    {
        // Les lignes s'écrivent en français
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void init()
    {
        QFile::remove(path());
        m_volume = 30;
        m_done.clear();
    }

    void actions_are_written_with_who_and_why()
    {
        Journal journal(path(), [this] { return m_now; });
        NashiCore core(&m_engine);
        core.setJournal(&journal);
        fill(core);

        core.request(u"volume"_s, u"50"_s);
        core.request(u"time"_s);
        core.request(u"app.open"_s, u"Firefox"_s);
        QCOMPARE(journal.entries().size(), 2);
        const Journal::Entry &first = journal.entries().first();
        // Des identifiants dans le fichier, du texte à l'écran
        QCOMPARE(first.who, Journal::Who::Airi);
        QCOMPARE(first.why, Journal::Why::Asked);
        QCOMPARE(first.what, u"Volume à 50 %."_s);
        QCOMPARE(first.kind, u"volume"_s);
        QCOMPARE(first.value, u"50"_s);
        QCOMPARE(first.language, u"fr"_s);
        const QVariantMap shown = journal.between().first().toMap();
        QCOMPARE(shown.value(u"who"_s).toString(), u"Airi"_s);
        QCOMPARE(shown.value(u"why"_s).toString(), u"tu l’avais demandé"_s);
        QCOMPARE(shown.value(u"what"_s).toString(), u"Volume à 50 %."_s);
        QCOMPARE(first.undoKind, u"volume"_s);

        // Une demande qui en fait une autre : une ligne
        core.request(u"object.note"_s, u"lait"_s);
        QCOMPARE(journal.entries().size(), 3);
        QCOMPARE(journal.entries().last().kind, u"object.note"_s);

        // Ce que tu fais toi-même dans un contrôle n'est pas écrit
        core.set(u"volume"_s, u"60"_s);
        core.adjust(u"volume"_s, u"70"_s);
        core.settle();
        QCOMPARE(journal.entries().size(), 3);
        QCOMPARE(m_volume, 70);

        // Une question en attente n'a rien fait
        QVERIFY(core.request(u"app.close"_s, u"Firefox"_s).value(u"confirm"_s).toBool());
        QCOMPARE(journal.entries().size(), 3);
    }

    void a_line_is_undone()
    {
        Journal journal(path(), [this] { return m_now; });
        NashiCore core(&m_engine);
        core.setJournal(&journal);
        fill(core);

        core.request(u"volume"_s, u"40"_s);
        core.request(u"volume"_s, u"80"_s);
        const qint64 first = journal.entries().at(0).id;
        const qint64 second = journal.entries().at(1).id;

        // « annule » barre la dernière ligne
        core.undo();
        QCOMPARE(m_volume, 40);
        QVERIFY(journal.entry(second)->undone);
        QVERIFY(!journal.between().at(1).toMap().value(u"undoable"_s).toBool());

        // « défaire » sur une ligne précise
        const QVariantMap done = core.undoEntry(first);
        QVERIFY2(!done.value(u"failed"_s).toBool(), qPrintable(done.value(u"message"_s).toString()));
        QCOMPARE(m_volume, 30);
        QVERIFY(journal.entry(first)->undone);
        QVERIFY(core.lastUndoable().isEmpty());
        // Ni deux fois, ni ce qui ne se défait pas
        QVERIFY(core.undoEntry(first).value(u"failed"_s).toBool());
        core.request(u"app.open"_s, u"Firefox"_s);
        QVERIFY(core.undoEntry(journal.entries().last().id).value(u"failed"_s).toBool());
        // Défaire n'ajoute pas de ligne
        QCOMPARE(journal.entries().size(), 3);
    }

    void other_programs_and_refusals()
    {
        Journal journal(path(), [this] { return m_now; });
        NashiCore core(&m_engine);
        core.setJournal(&journal);
        fill(core);
        PermissionStore store(m_dir.filePath(u"permissions.json"_s));
        Permissions permissions(&core, &store);
        Caller sync;
        sync.program = u"/home/moi/sync.py"_s;
        sync.name = u"sync.py"_s;

        // Rien de sensible : fait, au nom du programme
        QVariantMap result;
        permissions.run(sync, { u"volume"_s, u"45"_s }, false, [&result](const QVariantMap &map) { result = map; });
        QCOMPARE(journal.entries().last().who, u"sync.py"_s);
        QCOMPARE(journal.entries().last().why, Journal::Why::Harmless);
        QCOMPARE(journal.between().last().toMap().value(u"why"_s).toString(), u"rien de sensible : sans te demander"_s);
        // Après lui, c'est de nouveau Airi
        core.request(u"volume"_s, u"20"_s);
        QCOMPARE(journal.entries().last().who, Journal::Who::Airi);

        // Fermer une app : refusé, et écrit
        permissions.run(sync, { u"app.close"_s, u"Firefox"_s }, false, [&result](const QVariantMap &map) { result = map; });
        permissions.answer(Permissions::Deny);
        QVERIFY(result.value(u"denied"_s).toBool());
        QVERIFY(!m_done.contains(u"app.close"_s));
        const Journal::Entry &refused = journal.entries().last();
        QVERIFY(refused.refused);
        QCOMPARE(refused.who, Journal::Who::Core);
        QCOMPARE(refused.subject, u"sync.py"_s);
        QCOMPARE(refused.kind, u"app.close"_s);
        QVERIFY(refused.what.contains(u"sync.py"_s));
        QCOMPARE(refused.why, Journal::Why::NotAllowed);
        QCOMPARE(journal.between().last().toMap().value(u"why"_s).toString(), u"tu n’avais rien autorisé"_s);
        QVERIFY(!journal.between().last().toMap().value(u"undoable"_s).toBool());

        // Autorisé une fois : fait, et le journal dit pourquoi
        permissions.run(sync, { u"app.close"_s, u"Firefox"_s }, false, [&result](const QVariantMap &map) { result = map; });
        permissions.answer(Permissions::Once);
        QVERIFY(m_done.contains(u"app.close"_s));
        QCOMPARE(journal.entries().last().who, u"sync.py"_s);
        QCOMPARE(journal.entries().last().why, Journal::Why::AllowedOnce);
    }

    void another_language_describes_the_request()
    {
        Journal journal(path(), [this] { return m_now; });
        NashiCore core(&m_engine);
        core.setJournal(&journal);
        fill(core);
        PermissionStore store(m_dir.filePath(u"permissions.json"_s));
        Permissions permissions(&core, &store);
        Caller sync;
        sync.program = u"/home/moi/sync.py"_s;
        sync.name = u"sync.py"_s;

        core.request(u"volume"_s, u"50"_s);
        core.request(u"note.add"_s, u"lait"_s);
        core.request(u"object.note"_s, u"obj:42"_s);
        permissions.run(sync, { u"app.close"_s, u"Firefox"_s }, false, [](const QVariantMap &) {});
        permissions.answer(Permissions::Deny);
        QCOMPARE(journal.entries().size(), 4);

        // Lu dans une autre langue : la demande est redite dans celle de
        // l'écran (ici sans catalogue : le texte source des modèles)
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        const QVariantList rows = journal.between();
        QCOMPARE(rows.at(0).toMap().value(u"what"_s).toString(), u"Mettre le volume à 50 %"_s);
        QCOMPARE(rows.at(1).toMap().value(u"what"_s).toString(), u"Noter « lait »"_s);
        // Un identifiant d'objet ne se dit pas : le texte d'origine reste
        QCOMPARE(rows.at(2).toMap().value(u"what"_s).toString(), u"fait note.add"_s);
        QCOMPARE(rows.at(3).toMap().value(u"what"_s).toString(), u"a refusé à « sync.py » : Fermer Firefox"_s);

        // De retour en français : le texte d'origine, plus précis
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        QCOMPARE(journal.between().at(0).toMap().value(u"what"_s).toString(), u"Volume à 50 %."_s);
    }

    void old_files_are_read_as_they_were()
    {
        // Un journal d'avant : des textes traduits, sans langue
        QFile file(path());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"({"entries":[{"time":"2026-12-10T10:00:00","who":"Airi","what":"Volume à 40 %.",)"
                   R"("why":"tu l’avais demandé","kind":"volume"}]})");
        file.close();
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        Journal journal(path(), [this] { return m_now; });
        const QVariantMap row = journal.between().first().toMap();
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        QCOMPARE(row.value(u"who"_s).toString(), u"Airi"_s);
        QCOMPARE(row.value(u"what"_s).toString(), u"Volume à 40 %."_s);
        QCOMPARE(row.value(u"why"_s).toString(), u"tu l’avais demandé"_s);
    }

    void requests_are_described()
    {
        QCOMPARE(Journal::describe(u"volume.up"_s, {}), u"Monter le volume"_s);
        QCOMPARE(Journal::describe(u"app.open"_s, u"Firefox"_s), u"Ouvrir Firefox"_s);
        QCOMPARE(Journal::describe(u"file.open"_s, u"/home/moi/rapport.pdf"_s), u"Ouvrir rapport.pdf"_s);
        // Sans ce qu'il faut pour la dire : rien, le texte d'origine servira
        QCOMPARE(Journal::describe(u"app.open"_s, {}), QString());
        QCOMPARE(Journal::describe(u"app.open"_s, u"@previous"_s), QString());
        QCOMPARE(Journal::describe(u"object.trash"_s, u"obj:3"_s), QString());
        QCOMPARE(Journal::describe(u"inconnu"_s, u"x"_s), QString());
    }

    void periods_and_persistence()
    {
        {
            Journal journal(path(), [this] { return m_now; });
            Journal::Entry old;
            old.time = m_now.addDays(-1);
            old.who = Journal::Who::Airi;
            old.what = u"Volume à 10 %."_s;
            old.undoKind = u"volume"_s;
            old.undoValue = u"30"_s;
            journal.record(old);
            Journal::Entry today;
            today.who = Journal::Who::Core;
            today.what = u"a refusé"_s;
            today.refused = true;
            journal.record(today);
            QCOMPARE(journal.between().size(), 1);
            QCOMPARE(journal.between(m_now.addDays(-1).date().startOfDay(), m_now.date().startOfDay()).size(), 1);
        }
        // Relu après un redémarrage, lisible par toi seul
        QVERIFY(QFile::exists(path()));
        QCOMPARE(QFile(path()).permissions() & (QFileDevice::ReadGroup | QFileDevice::ReadOther), QFileDevice::Permissions());
        Journal again(path(), [this] { return m_now; });
        QCOMPARE(again.entries().size(), 2);
        QVERIFY(again.entries().last().refused);
        QCOMPARE(again.entries().first().undoValue, u"30"_s);
        QCOMPARE(again.entries().first().language, u"fr"_s);

        // Ce qui a plus de 30 jours est oublié
        m_now = m_now.addDays(31);
        Journal later(path(), [this] { return m_now; });
        QVERIFY(later.entries().isEmpty());
    }

    void asked_in_the_line_and_to_airi()
    {
        Journal journal(path(), [this] { return m_now; });
        NashiCore core(&m_engine);
        core.setJournal(&journal);
        fill(core);
        journal.registerIn(core);
        core.request(u"volume"_s, u"50"_s);

        const QVariantList rows = core.answers(u"journal.show"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"ui"_s).toString(), u"journal:"_s);
        QVERIFY(rows.first().toMap().value(u"title"_s).toString().contains(u"aujourd’hui"_s));
        QCOMPARE(core.answers(u"journal.show"_s, u"hier"_s).first().toMap().value(u"ui"_s).toString(), u"journal:hier"_s);

        QSignalSpy shown(&journal, &Journal::shown);
        const ActionResult today = core.run({ u"journal.show"_s, {} });
        QVERIFY(today.message.contains(u"Volume à 50 %."_s));
        QCOMPARE(shown.size(), 1);
        const ActionResult yesterday = core.run({ u"journal.show"_s, u"hier"_s });
        QCOMPARE(shown.last().at(0).toDateTime(), m_now.addDays(-1).date().startOfDay());
        QCOMPARE(journal.heading(), u"hier"_s);
        QVERIFY(yesterday.message.startsWith(u"Rien"_s));
        QVERIFY(core.run({ u"journal.show"_s, u"blablabla"_s }).failed);
        // Lire le journal n'est pas écrit au journal
        QCOMPARE(journal.entries().size(), 1);
    }
};

QTEST_GUILESS_MAIN(TestJournal)
#include "tst_journal.moc"
