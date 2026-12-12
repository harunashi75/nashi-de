// Nashi Core : registre des capacités, confirmations, contexte et phrases.

#include "intentengine.h"
#include "nashicore.h"

#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

class TestCore : public QObject
{
    Q_OBJECT

    IntentEngine m_engine;
    QStringList m_done;

    Capability capability(const QString &id, const QStringList &kinds, const QStringList &sensitive = {})
    {
        Capability result;
        result.id = id;
        result.kinds = kinds;
        result.sensitive = sensitive;
        result.run = [this](const Intent &intent) {
            m_done.append(intent.kind + u':' + intent.value);
            return ActionResult { u"fait "_s + intent.kind };
        };
        return result;
    }

    void fill(NashiCore &core)
    {
        core.add(capability(u"audio"_s, { u"volume"_s, u"volume."_s }));
        core.add(capability(u"session"_s, { u"session."_s }, { u"session.reboot"_s, u"session.poweroff"_s }));
    }

private slots:
    void init() { m_done.clear(); }

    void kinds_match_exactly_or_by_prefix()
    {
        const Capability audio = capability(u"audio"_s, { u"volume"_s, u"volume."_s });
        QVERIFY(audio.handles(u"volume"_s));
        QVERIFY(audio.handles(u"volume.up"_s));
        QVERIFY(!audio.handles(u"volumes"_s));
        QVERIFY(!audio.handles(u"brightness"_s));
    }

    void runs_the_capability_and_announces_it()
    {
        NashiCore core(&m_engine);
        fill(core);
        QSignalSpy spy(&core, &NashiCore::responded);
        const ActionResult result = core.run({ u"volume"_s, u"30"_s });
        QCOMPARE(result.message, u"fait volume"_s);
        QCOMPARE(m_done, QStringList { u"volume:30"_s });
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.first().at(1).toBool(), true);
    }

    void unknown_requests_fail_without_acting()
    {
        NashiCore core(&m_engine);
        fill(core);
        QSignalSpy spy(&core, &NashiCore::responded);
        const ActionResult result = core.run({ u"web.open"_s, u"youtube"_s });
        QVERIFY(result.failed);
        QVERIFY(m_done.isEmpty());
        QCOMPARE(spy.first().at(1).toBool(), false);
    }

    void sensitive_requests_wait_for_a_yes()
    {
        NashiCore core(&m_engine);
        fill(core);
        const ActionResult asked = core.run({ u"session.reboot"_s, {} });
        QVERIFY(asked.confirm);
        QVERIFY(m_done.isEmpty());
        const ActionResult done = core.runConfirmed({ u"session.reboot"_s, {} });
        QVERIFY(!done.confirm);
        QCOMPARE(m_done, QStringList { u"session.reboot:"_s });
    }

    void corrected_requests_confirm_only_where_asked()
    {
        Capability session = capability(u"session"_s, { u"session."_s });
        session.sensitiveWhenCorrected = { u"session."_s };
        Intent typo { u"session.lock"_s, {} };
        typo.corrected = true;
        QVERIFY(session.needsConfirmation(typo));
        typo.corrected = false;
        QVERIFY(!session.needsConfirmation(typo));
    }

    void a_sentence_is_understood_and_run()
    {
        NashiCore core(&m_engine);
        fill(core);
        const QVariantMap answer = core.ask(u"mets le volume à 30"_s);
        QVERIFY(answer.value(u"understood"_s).toBool());
        QCOMPARE(m_done, QStringList { u"volume:30"_s });
    }

    void a_sentence_core_cannot_do_goes_back_to_the_caller()
    {
        NashiCore core(&m_engine);
        fill(core);
        // Ni « bonjour » ni « ouvre le terminal » (pas de capacité enregistrée)
        QVERIFY(!core.ask(u"bonjour"_s).value(u"understood"_s).toBool());
        QVERIFY(!core.ask(u"ouvre le terminal"_s).value(u"understood"_s).toBool());
        QVERIFY(m_done.isEmpty());
    }

    void a_question_is_answered_by_the_next_sentence()
    {
        NashiCore core(&m_engine);
        fill(core);
        QVariantMap answer = core.ask(u"redémarre"_s);
        QVERIFY(answer.value(u"awaiting"_s).toBool());
        QCOMPARE(core.state(), u"awaiting"_s);
        QVERIFY(m_done.isEmpty());
        answer = core.ask(u"oui"_s);
        QVERIFY(!answer.value(u"awaiting"_s).toBool());
        QCOMPARE(core.state(), u"idle"_s);
        QCOMPARE(m_done, QStringList { u"session.reboot:"_s });
    }

    void no_or_another_sentence_drops_the_question()
    {
        NashiCore core(&m_engine);
        fill(core);
        core.ask(u"redémarre"_s);
        core.ask(u"non"_s);
        QVERIFY(m_done.isEmpty());
        QCOMPARE(core.state(), u"idle"_s);

        core.ask(u"redémarre"_s);
        core.ask(u"mets le volume à 20"_s);
        QCOMPARE(m_done, QStringList { u"volume:20"_s });
        // Le « oui » d'après ne redémarre rien
        core.ask(u"oui"_s);
        QCOMPARE(m_done, QStringList { u"volume:20"_s });
    }

    void again_repeats_the_last_request()
    {
        NashiCore core(&m_engine);
        fill(core);
        core.ask(u"monte le volume"_s);
        core.ask(u"encore"_s);
        QCOMPARE(m_done, (QStringList { u"volume.up:"_s, u"volume.up:"_s }));
    }

    void answers_come_from_the_capability_and_flag_sensitive_actions()
    {
        NashiCore core(&m_engine);
        fill(core);
        Capability agenda = capability(u"agenda"_s, { u"agenda"_s });
        agenda.answer = [](const Intent &) {
            return QVariantList {
                QVariantMap { { u"title"_s, u"Dentiste"_s }, { u"kind"_s, u"volume"_s }, { u"value"_s, u"10"_s } },
                QVariantMap { { u"title"_s, u"Éteindre"_s }, { u"kind"_s, u"session.poweroff"_s } },
                QVariantMap { { u"title"_s, u"Info"_s } },
            };
        };
        core.add(agenda);
        const QVariantList rows = core.answers(u"agenda"_s);
        QCOMPARE(rows.size(), 3);
        QVERIFY(!rows.at(0).toMap().value(u"confirm"_s).toBool());
        QVERIFY(rows.at(1).toMap().value(u"confirm"_s).toBool());
        QVERIFY(!rows.at(2).toMap().value(u"confirm"_s).toBool());
        // Une demande sans réponse à montrer
        QVERIFY(core.answers(u"volume"_s, u"30"_s).isEmpty());
        QVERIFY(core.answers(u"inconnu"_s).isEmpty());
    }

    void prepare_and_watch()
    {
        NashiCore core(&m_engine);
        QStringList prepared;
        Capability wifi = capability(u"wifi"_s, { u"wifi"_s });
        wifi.prepare = [&prepared](const Intent &intent) { prepared.append(intent.kind); };
        core.add(wifi);
        core.prepare(u"wifi"_s);
        core.prepare(u"volume"_s);
        QCOMPARE(prepared, QStringList { u"wifi"_s });

        QObject source;
        QObject::connect(&source, &QObject::objectNameChanged, &core, [] {});
        core.watch(&source, &QObject::objectNameChanged);
        QSignalSpy spy(&core, &NashiCore::revisionChanged);
        source.setObjectName(u"x"_s);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(core.revision(), 1);
    }

    void undo_reverts_the_last_action_that_can_be_undone()
    {
        NashiCore core(&m_engine);
        Capability audio;
        audio.id = u"audio"_s;
        audio.kinds = { u"volume"_s };
        int level = 20;
        audio.run = [&level](const Intent &intent) {
            ActionResult result { u"Volume à "_s + intent.value };
            result.undoKind = u"volume"_s;
            result.undoValue = QString::number(level);
            level = intent.value.toInt();
            return result;
        };
        core.add(audio);
        QVERIFY(core.undo().failed);
        core.run({ u"volume"_s, u"50"_s });
        core.run({ u"volume"_s, u"70"_s });
        QCOMPARE(level, 70);
        QCOMPARE(core.lastUndoable(), u"Volume à 70"_s);
        QVERIFY(!core.undo().failed);
        QCOMPARE(level, 50);
        QVERIFY(!core.undo().failed);
        QCOMPARE(level, 20);
        // Défaire n'est pas lui-même à défaire
        QVERIFY(core.undo().failed);
        QVERIFY(core.lastUndoable().isEmpty());
    }

    void undo_is_understood_in_a_sentence_and_answered_by_the_bar()
    {
        NashiCore core(&m_engine);
        fill(core);
        QVERIFY(core.ask(u"annule"_s).value(u"understood"_s).toBool());
        const QVariantList rows = core.answers(u"undo"_s);
        QCOMPARE(rows.size(), 1);
        QVERIFY(rows.first().toMap().value(u"kind"_s).toString().isEmpty());
    }

    void context_is_shared_whoever_asked()
    {
        NashiCore core(&m_engine);
        fill(core);
        // Une demande faite par la barre (déjà comprise) ...
        core.run({ u"volume.up"_s, {} });
        // ... se répète par « encore », d'où qu'il vienne
        Intent again { u"again"_s, {} };
        QVERIFY(core.resolve(&again));
        QCOMPARE(again.kind, u"volume.up"_s);
        Intent value { u"again.value"_s, u"40"_s };
        QVERIFY(core.resolve(&value));
        QCOMPARE(value.kind, u"volume"_s);
        QCOMPARE(value.value, u"40"_s);
        Intent other { u"wifi.on"_s, {} };
        QVERIFY(core.resolve(&other));
        QCOMPARE(other.kind, u"wifi.on"_s);
    }

    void again_without_context_is_not_resolved()
    {
        NashiCore core(&m_engine);
        fill(core);
        Intent again { u"again"_s, {} };
        QVERIFY(!core.resolve(&again));
    }

    void capabilities_are_listed_and_replaced_by_id()
    {
        NashiCore core(&m_engine);
        fill(core);
        core.add(capability(u"audio"_s, { u"volume"_s }));
        QCOMPARE(core.capabilities().size(), 3);
        QCOMPARE(core.describeCapabilities().size(), 3);
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
