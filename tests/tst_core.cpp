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

    void capabilities_are_listed_and_replaced_by_id()
    {
        NashiCore core(&m_engine);
        fill(core);
        core.add(capability(u"audio"_s, { u"volume"_s }));
        QCOMPARE(core.capabilities().size(), 2);
        QCOMPARE(core.describeCapabilities().size(), 2);
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
