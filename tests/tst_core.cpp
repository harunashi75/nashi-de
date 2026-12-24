// Nashi Core : registre des capacités, confirmations, contexte et phrases.

#include "controls.h"
#include "intentengine.h"
#include "nashicore.h"
#include "settingspages.h"
#include "systemcapabilities.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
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
    // « ouvre les réglages réseau » : une page par son nom, en français, par
    // son identifiant, ou par un mot-clé ; rien si elle n'existe pas
    void settingsPageByName()
    {
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"réseau"_s), u"network"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"Network"_s), u"network"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"wifi"_s), u"network"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"du clavier"_s), u"keyboard"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"les notifications"_s), u"notifications"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"langue"_s), u"region"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"default apps"_s), u"default-apps"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, u"zorglub"_s), QString());

        IntentEngine engine;
        NashiCore core(&engine);
        QString opened;
        SystemCapabilities capabilities({ .openSettings = [&opened](const QString &page) { opened = page; } });
        capabilities.registerIn(core);
        const ActionResult result = core.run({ u"settings.page"_s, u"son"_s });
        QVERIFY(!result.failed);
        QCOMPARE(opened, u"sound"_s);
        QVERIFY(core.run({ u"settings.page"_s, u"zorglub"_s }).failed);
        const QList<Intent> asked = engine.analyze(u"ouvre les réglages réseau"_s);
        QCOMPARE(asked.value(0).kind, u"settings.page"_s);
        QCOMPARE(SystemCapabilities::settingsPage(m_engine, asked.value(0).value), u"network"_s);
        QCOMPARE(engine.analyze(u"open network settings"_s).value(0).kind, u"settings.page"_s);
    }

    // La liste de Core est celle de Nashi Réglages, et chaque page a ses mots
    // en français et en anglais
    void settingsPagesMatchSettings()
    {
        QStringList listed;
        for (const SettingsPage &page : settingsPages())
            listed.append(QString::fromLatin1(page.id));

        QFile source(QStringLiteral(NASHI_SOURCE_DIR "/apps/settings/home/Main.qml"));
        QVERIFY(source.open(QIODevice::ReadOnly));
        static const QRegularExpression entry(u"\\{ id: \"([a-z-]+)\", icon: "_s);
        QStringList shown;
        for (auto found = entry.globalMatch(QString::fromUtf8(source.readAll())); found.hasNext();)
            shown.append(found.next().captured(1));
        QCOMPARE(listed, shown);

        for (const QString &language : { u"fr"_s, u"en"_s }) {
            QFile file(QStringLiteral(NASHI_SOURCE_DIR "/apps/airi/intents/lexicon/") + language + u".json"_s);
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QJsonObject words = QJsonDocument::fromJson(file.readAll()).object().value("words"_L1).toObject();
            for (const QString &page : std::as_const(listed))
                QVERIFY2(!words.value(u"settings:"_s + page).toArray().isEmpty(), qPrintable(language + u' ' + page));
        }
    }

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

    void spatial_is_switched_listed_and_undone()
    {
        NashiCore core(&m_engine);
        bool enabled = false;
        QStringList surfaces;
        SystemCapabilities::Controls controls;
        controls.spatialEnabled = [&enabled] { return enabled; };
        controls.setSpatialEnabled = [&enabled](bool on) { enabled = on; };
        controls.windows = [] {
            return QVariantList {
                QVariantMap { { u"title"_s, u"Terminal"_s }, { u"desktopFileName"_s, u"term"_s }, { u"spatial"_s, u"dormant"_s } },
                QVariantMap { { u"title"_s, u"Firefox"_s }, { u"desktopFileName"_s, u"ff"_s }, { u"spatial"_s, u"focus"_s } },
                QVariantMap { { u"title"_s, u"Autre"_s }, { u"desktopFileName"_s, u"x"_s } },
            };
        };
        controls.surfaceAction = [&surfaces](const QString &action, const QString &id) {
            surfaces.append(action + u':' + id);
            return 1;
        };
        controls.countWindows = [](const QString &) { return 1; };
        SystemCapabilities system(controls);
        system.registerIn(core);

        // Désactivé : une ligne qui propose de l'activer
        QVariantList rows = core.answers(u"spatial.list"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"kind"_s).toString(), u"spatial.on"_s);

        QVERIFY(!core.run({ u"spatial.on"_s, {} }).failed);
        QVERIFY(enabled);
        QVERIFY(core.undo().message.contains(u"désactivé"_s));
        QVERIFY(!enabled);
        core.run({ u"spatial.on"_s, {} });

        // Les surfaces, au premier plan d'abord ; celle sans état est ignorée
        rows = core.answers(u"spatial.list"_s);
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows.at(0).toMap().value(u"title"_s).toString(), u"Firefox"_s);
        QCOMPARE(rows.at(1).toMap().value(u"title"_s).toString(), u"Terminal"_s);
        QCOMPARE(rows.at(0).toMap().value(u"kind"_s).toString(), u"spatial.focus.id"_s);
        QCOMPARE(rows.at(0).toMap().value(u"value"_s).toString(), u"ff"_s);
        QVERIFY(core.run({ u"spatial.list"_s, {} }).message.contains(u"Firefox"_s));

        // Réduire une surface se défait en la ramenant
        core.run({ u"spatial.dormant.id"_s, u"ff"_s });
        QCOMPARE(surfaces, QStringList { u"dormant:ff"_s });
        core.undo();
        QCOMPARE(surfaces.last(), u"restore:ff"_s);
    }

    // L'hibernation passe par la ligne : endormir, lister, réveiller, défaire
    void a_space_is_named_and_unnamed()
    {
        QString name = u"Espace 2"_s;
        SystemCapabilities::Controls controls;
        controls.spaceName = [&name] { return name; };
        controls.nameSpace = [&name](const QString &chosen) { name = chosen; };
        SystemCapabilities system(controls);
        NashiCore core(&m_engine);
        system.registerIn(core);

        QVERIFY(core.run({ u"space.name"_s, u" travail "_s }).message.contains(u"travail"_s));
        QCOMPARE(name, u"travail"_s);
        core.undo();
        QCOMPARE(name, u"Espace 2"_s);
    }

    void surfaces_hibernate_and_wake()
    {
        NashiCore core(&m_engine);
        QVariantList asleep;
        QStringList woken;
        int answer = SystemCapabilities::Falling;
        SystemCapabilities::Controls controls;
        controls.spatialEnabled = [] { return true; };
        controls.setSpatialEnabled = [](bool) {};
        controls.windows = [] {
            return QVariantList { QVariantMap { { u"title"_s, u"Qt"_s }, { u"internalId"_s, u"w1"_s },
                                                { u"desktopFileName"_s, u"firefox"_s }, { u"spatial"_s, u"coexist"_s } } };
        };
        controls.hibernate = [&](const QString &target, QString *key) {
            if (answer == SystemCapabilities::Falling) {
                *key = u"k1"_s;
                asleep.append(QVariantMap { { u"key"_s, u"k1"_s }, { u"title"_s, u"Qt"_s }, { u"app"_s, u"firefox"_s } });
            }
            woken.append(u"sleep:"_s + target);
            return answer;
        };
        controls.asleep = [&asleep] { return asleep; };
        controls.wake = [&](const QString &key) {
            woken.append(u"wake:"_s + key);
            asleep.removeIf([&key](const QVariant &entry) { return entry.toMap().value(u"key"_s) == key; });
            return true;
        };
        SystemCapabilities system(controls);
        system.registerIn(core);

        // Une fenêtre du navigateur, par son titre
        const ActionResult slept = core.run({ u"spatial.hibernate"_s, u"Qt"_s });
        QVERIFY2(!slept.failed, qPrintable(slept.message));
        QCOMPARE(woken, QStringList { u"sleep:window:w1"_s });
        // Elle est dans la liste des surfaces, un clic la réveille
        const QVariantList rows = core.answers(u"spatial.list"_s);
        QCOMPARE(rows.last().toMap().value(u"kind"_s).toString(), u"spatial.restore.id"_s);
        QCOMPARE(rows.last().toMap().value(u"value"_s).toString(), u"asleep:k1"_s);
        // « Annule » la réveille
        core.undo();
        QCOMPARE(woken.last(), u"wake:k1"_s);
        QVERIFY(asleep.isEmpty());

        // « Ramène Qt » réveille ce qui dort sous ce nom
        core.run({ u"spatial.hibernate"_s, u"Qt"_s });
        QVERIFY(!core.run({ u"spatial.restore"_s, u"qt"_s }).failed);
        QCOMPARE(woken.last(), u"wake:k1"_s);
        QVERIFY(core.run({ u"spatial.restore.id"_s, u"asleep:k1"_s }).failed);

        // Ce qui ne sait pas revenir, ou est occupé, reste ouvert : on le dit
        answer = SystemCapabilities::Incompatible;
        QVERIFY(core.run({ u"spatial.hibernate"_s, u"Qt"_s }).message.contains(u"de côté"_s));
        answer = SystemCapabilities::Busy;
        QVERIFY(core.run({ u"spatial.hibernate"_s, u"Qt"_s }).failed);
    }

    // Les réglages dans la barre : des lignes, et rien sans le matériel
    void settings_panels_are_answered_without_hardware()
    {
        NashiCore core(&m_engine);
        SystemCapabilities system({});
        system.registerIn(core);

        const QVariantList index = core.answers(u"panel.settings"_s);
        QVERIFY(!index.isEmpty());
        QCOMPARE(index.first().toMap().value(u"ui"_s).toString(), u"ask:wifi"_s);
        QVERIFY(index.first().toMap().value(u"keep"_s).toBool());
        QCOMPARE(core.answers(u"panel.bluetooth"_s).size(), 1);
        QVERIFY(core.answers(u"panel.sound"_s).isEmpty());
        QVERIFY(core.answers(u"panel.appearance"_s).isEmpty());
        // Demandé en texte : la même liste
        QVERIFY(!core.run({ u"panel.settings"_s, {} }).failed);
        // Un autre programme doit demander avant de jumeler
        Intent pair { u"bluetooth.pair"_s, u"AA"_s };
        pair.corrected = true;
        QVERIFY(core.find(pair.kind)->needsConfirmation(pair));
        QVERIFY(!core.find(pair.kind)->needsConfirmation({ u"bluetooth.pair"_s, u"AA"_s }));
    }

    // Une action de session inconnue est refusée : elle n'éteint rien
    void unknown_session_actions_are_refused()
    {
        NashiCore core(&m_engine);
        SystemCapabilities system({});
        system.registerIn(core);

        QVERIFY(core.find(u"session.poweroff"_s));
        QVERIFY(core.find(u"session.lock"_s));
        QVERIFY(!core.find(u"session.inconnue"_s));
        QVERIFY(core.run({ u"session.inconnue"_s, {} }).failed);
        // Sans gestion de l'énergie : un refus, pas un plantage
        QVERIFY(core.run({ u"session.lock"_s, {} }).failed);
    }

    void terminal_folders_are_found_by_name()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        QVERIFY(QDir().mkpath(home.filePath(u"Downloads/nashi_os/src"_s)));
        QVERIFY(QDir().mkpath(home.filePath(u"work/src"_s)));
        qputenv("HOME", home.path().toUtf8());

        NashiCore core(&m_engine);
        QStringList started;
        SystemCapabilities::Controls controls;
        controls.startTerminal = [&started](const QString &path) {
            started.append(path);
            return true;
        };
        SystemCapabilities system(controls);
        system.registerIn(core);

        // Un dossier introuvable
        const ActionResult missing = core.run({ u"terminal.open"_s, u"nexistepas"_s });
        QVERIFY(missing.failed);
        QVERIFY(missing.message.contains(u"Je ne trouve pas de dossier"_s));
        // Un nom unique : le terminal s'ouvre dans ce dossier
        const ActionResult found = core.run({ u"terminal.open"_s, u"Nashi_OS"_s });
        QVERIFY(!found.failed);
        QCOMPARE(started, QStringList { home.filePath(u"Downloads/nashi_os"_s) });
        // Un nom connu
        QVERIFY(QDir().mkpath(home.filePath(u"Downloads"_s)));
        qputenv("XDG_DOWNLOAD_DIR", home.filePath(u"Downloads"_s).toUtf8());
        QVERIFY(!core.run({ u"terminal.open"_s, u"téléchargements"_s }).failed);
        QCOMPARE(started.size(), 2);
        // Deux dossiers du même nom : on demande lequel
        const ActionResult many = core.run({ u"terminal.open"_s, u"src"_s });
        QCOMPARE(many.choices.size(), 2);
        QCOMPARE(many.choiceKind, u"terminal.path"_s);
    }

    void a_failed_step_stops_the_rest()
    {
        NashiCore core(&m_engine);
        fill(core);
        Capability failing = capability(u"apps"_s, { u"app.open"_s });
        failing.run = [this](const Intent &intent) {
            m_done.append(intent.kind + u':' + intent.value);
            ActionResult result { u"introuvable"_s };
            result.failed = true;
            return result;
        };
        core.add(failing);
        const QVariantMap answer = core.ask(u"ouvre Steam et mets le volume à 30"_s);
        QCOMPARE(m_done, QStringList { u"app.open:Steam"_s });
        QVERIFY(answer.value(u"failed"_s).toBool());
        QVERIFY(answer.value(u"reply"_s).toString().contains(u"arrête"_s));
    }

    void steps_after_a_question_wait_for_the_yes()
    {
        NashiCore core(&m_engine);
        fill(core);
        // « redémarre » attend un oui : le volume d'après aussi
        QVariantMap answer = core.ask(u"redémarre et mets le volume à 30"_s);
        QVERIFY(answer.value(u"awaiting"_s).toBool());
        QVERIFY(m_done.isEmpty());
        answer = core.ask(u"oui"_s);
        QCOMPARE(m_done, (QStringList { u"session.reboot:"_s, u"volume:30"_s }));
        // Un non abandonne tout
        m_done.clear();
        core.ask(u"redémarre et mets le volume à 30"_s);
        core.ask(u"non"_s);
        QVERIFY(m_done.isEmpty());
    }

    void close_all_keeps_what_is_asked_and_waits_for_a_yes()
    {
        NashiCore core(&m_engine);
        QStringList closed;
        SystemCapabilities::Controls controls;
        controls.windows = [] {
            return QVariantList {
                QVariantMap { { u"desktopFileName"_s, u"netflix"_s }, { u"title"_s, u"Netflix"_s } },
                QVariantMap { { u"desktopFileName"_s, u"discord"_s }, { u"title"_s, u"Discord"_s } },
                QVariantMap { { u"desktopFileName"_s, u"steam"_s }, { u"title"_s, u"Steam"_s } },
                QVariantMap { { u"desktopFileName"_s, u"org.nashi.Desktop"_s }, { u"title"_s, u"Nashi"_s } },
            };
        };
        controls.closeWindows = [&closed](const QString &id) {
            closed.append(id);
            return 1;
        };
        SystemCapabilities system(controls);
        system.registerIn(core);

        QVariantMap answer = core.ask(u"ferme tout et garde Netflix"_s);
        QVERIFY(answer.value(u"awaiting"_s).toBool());
        QVERIFY(closed.isEmpty());
        QVERIFY(answer.value(u"reply"_s).toString().contains(u"Discord"_s));
        QVERIFY(!answer.value(u"reply"_s).toString().contains(u"Netflix"_s));
        core.ask(u"oui"_s);
        QCOMPARE(closed, (QStringList { u"discord"_s, u"steam"_s }));
    }

    void quitting_an_app_ends_its_processes_and_children()
    {
        QProcess parent;
        parent.start(u"sh"_s, { u"-c"_s, u"sleep 60 & wait"_s });
        QVERIFY(parent.waitForStarted());
        QTest::qWait(300);

        NashiCore core(&m_engine);
        SystemCapabilities::Controls controls;
        const qint64 pid = parent.processId();
        controls.windows = [pid] {
            return QVariantList { QVariantMap { { u"desktopFileName"_s, u"fakeapp"_s },
                { u"title"_s, u"FakeApp"_s }, { u"pid"_s, QString::number(pid) } } };
        };
        SystemCapabilities system(controls);
        system.registerIn(core);

        QVERIFY(core.run({ u"app.quit"_s, u"fakeapp"_s }).confirm);
        QVERIFY(!core.runConfirmed({ u"app.quit"_s, u"fakeapp"_s }).failed);
        QVERIFY(parent.waitForFinished(3000));
        QVERIFY(core.runConfirmed({ u"app.quit"_s, u"inconnue"_s }).failed);
    }

    void the_previous_app_is_found_from_the_context()
    {
        NashiCore core(&m_engine);
        core.add(capability(u"apps"_s, { u"app.open"_s, u"spatial."_s }));
        core.run({ u"app.open"_s, u"Netflix"_s });
        Intent focus { u"spatial.focus"_s, u"@previous"_s };
        QVERIFY(core.resolve(&focus));
        QCOMPARE(focus.value, u"Netflix"_s);
        NashiCore empty(&m_engine);
        Intent none { u"spatial.focus"_s, u"@previous"_s };
        QVERIFY(!empty.resolve(&none));
    }

    // Interface éphémère : les capacités déclarent, Core rassemble
    void controls_are_declared_and_merged()
    {
        NashiCore core(&m_engine);
        int level = 30;
        QStringList prepared;
        Capability audio = capability(u"audio"_s, { u"volume"_s });
        audio.run = [&level](const Intent &intent) {
            const int before = level;
            level = intent.value.toInt();
            ActionResult result { u"Volume à %1."_s.arg(level) };
            result.undoKind = u"volume"_s;
            result.undoValue = QString::number(before);
            return result;
        };
        audio.controls = { { u"son"_s, u"Son"_s, { u"volume"_s } } };
        audio.control = [&level](const QString &) {
            return QVariantList { Controls::level(u"volume"_s, u"volume"_s, level, QString::number(level), u"volume"_s) };
        };
        audio.prepare = [&prepared](const Intent &intent) { prepared.append(intent.kind + u':' + intent.value); };
        core.add(audio);
        // Une autre capacité ajoute sa partie au même contrôle
        Capability mic = capability(u"mic"_s, { u"mic."_s });
        mic.controls = { { u"son"_s, u"Son"_s, { u"mic."_s } }, { u"lumière"_s, u"Lumière"_s, {} } };
        mic.control = [](const QString &name) {
            return name == u"son"_s ? QVariantList { Controls::toggle(u"mic"_s, u"micro"_s, true, { u"coupé"_s, u"ouvert"_s },
                                                                      u"mic.on"_s, u"mic.off"_s) }
                                    : QVariantList {};
        };
        core.add(mic);

        const QVariantMap son = core.control(u"SON"_s);
        QCOMPARE(son.value(u"name"_s).toString(), u"son"_s);
        QCOMPARE(son.value(u"title"_s).toString(), u"Son"_s);
        const QVariantList parts = son.value(u"parts"_s).toList();
        QCOMPARE(parts.size(), 2);
        QCOMPARE(parts.at(0).toMap().value(u"type"_s).toString(), u"level"_s);
        QCOMPARE(parts.at(1).toMap().value(u"text"_s).toString(), u"ouvert"_s);
        QCOMPARE(Controls::summary(parts), u"30 · ouvert"_s);
        // Sans accent, et un contrôle sans partie ne se montre pas
        QCOMPARE(core.control(u"lumiere"_s).value(u"name"_s).toString(), u"lumière"_s);
        QVERIFY(core.control(u"inconnu"_s).value(u"parts"_s).toList().isEmpty());
        QCOMPARE(core.controlFor(u"volume"_s), u"son"_s);
        QCOMPARE(core.controlFor(u"mic.off"_s), u"son"_s);
        QVERIFY(core.controlFor(u"session.reboot"_s).isEmpty());
        QCOMPARE(core.controlList().size(), 2);

        // Le montrer : ce qu'il faut est cherché, puis le bureau le dessine
        QSignalSpy requested(&core, &NashiCore::controlRequested);
        QVERIFY(core.showControl(u"son"_s));
        QCOMPARE(requested.size(), 1);
        QCOMPARE(requested.first().first().toString(), u"son"_s);
        QCOMPARE(prepared, QStringList { u"control:son"_s });
        QVERIFY(!core.showControl(u"lumière"_s));

        // Dans la barre, une ligne qui l'ouvre ; demandé à Airi, il apparaît
        const QVariantList rows = core.answers(u"control"_s, u"son"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"ui"_s).toString(), u"control:son"_s);
        QCOMPARE(rows.first().toMap().value(u"subtitle"_s).toString(), u"30 · ouvert"_s);
        QCOMPARE(core.run({ u"control"_s, u"son"_s }).message, u"Son : 30 · ouvert"_s);
        QCOMPARE(requested.size(), 2);
        QVERIFY(core.run({ u"control"_s, u"rien"_s }).failed);
        QVERIFY(core.describeCapabilities().last().toMap().value(u"controls"_s).toStringList().contains(u"son"_s));
    }

    // Glisser un niveau : chaque valeur s'applique, « annule » revient au début
    void a_gesture_is_undone_at_once()
    {
        NashiCore core(&m_engine);
        int level = 30;
        Capability audio = capability(u"audio"_s, { u"volume"_s });
        audio.run = [&level](const Intent &intent) {
            const int before = level;
            level = intent.value.toInt();
            ActionResult result { u"Volume à %1."_s.arg(level) };
            result.undoKind = u"volume"_s;
            result.undoValue = QString::number(before);
            return result;
        };
        core.add(audio);
        QSignalSpy said(&core, &NashiCore::responded);
        for (const int value : { 35, 48, 62 })
            core.adjust(u"volume"_s, QString::number(value));
        core.settle();
        QCOMPARE(level, 62);
        // Airi ne dit rien pendant le geste
        QCOMPARE(said.size(), 0);
        QCOMPARE(core.lastUndoable(), u"Volume à 62."_s);
        core.undo();
        QCOMPARE(level, 30);
        QVERIFY(core.lastUndoable().isEmpty());

        // Deux gestes : deux retours
        core.adjust(u"volume"_s, u"40"_s);
        core.settle();
        core.adjust(u"volume"_s, u"50"_s);
        core.settle();
        core.undo();
        QCOMPARE(level, 40);
        core.undo();
        QCOMPARE(level, 30);

        // Ce qui demande un oui ne se glisse pas
        core.add(capability(u"session"_s, { u"session."_s }, { u"session.reboot"_s }));
        QVERIFY(core.adjust(u"session.reboot"_s, {}).value(u"failed"_s).toBool());
        QVERIFY(!m_done.contains(u"session.reboot:"_s));
    }

    // Les réglages du bureau en contrôles : la veilleuse, sans autre matériel
    void system_controls_follow_the_hardware()
    {
        NashiCore core(&m_engine);
        int night = 0;
        SystemCapabilities::Controls controls;
        controls.nightLight = [&night] { return night; };
        controls.setNightLight = [&night](bool on) { night = on ? 1 : 0; };
        SystemCapabilities system(controls);
        system.registerIn(core);

        const QVariantList parts = core.control(u"veilleuse"_s).value(u"parts"_s).toList();
        QCOMPARE(parts.size(), 1);
        QCOMPARE(parts.first().toMap().value(u"type"_s).toString(), u"switch"_s);
        QCOMPARE(parts.first().toMap().value(u"on"_s).toBool(), false);
        // « lumière » sans luminosité réglable : seulement la veilleuse
        QCOMPARE(core.control(u"lumière"_s).value(u"parts"_s).toList().size(), 1);
        QVERIFY(core.control(u"son"_s).value(u"parts"_s).toList().isEmpty());

        QVERIFY(!core.run({ u"nightlight.on"_s, {} }).failed);
        QCOMPARE(night, 1);
        QCOMPARE(core.controlFor(u"nightlight.on"_s), u"veilleuse"_s);
        QVERIFY(core.control(u"veilleuse"_s).value(u"parts"_s).toList().first().toMap().value(u"on"_s).toBool());
        core.undo();
        QCOMPARE(night, 0);

        // « écran » dans la barre : une ligne qui ouvre le contrôle
        const QVariantList rows = core.answers(u"panel.display"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"ui"_s).toString(), u"control:lumière"_s);
        // Sans Bluetooth : le contrôle le dit
        QCOMPARE(core.control(u"bluetooth"_s).value(u"parts"_s).toList().first().toMap().value(u"type"_s).toString(),
                 u"info"_s);

        // Sans veilleuse non plus : rien à montrer
        night = -1;
        QVERIFY(core.control(u"veilleuse"_s).value(u"parts"_s).toList().isEmpty());
        QVERIFY(core.run({ u"nightlight.on"_s, {} }).failed);
    }

    void capabilities_are_listed_and_replaced_by_id()
    {
        NashiCore core(&m_engine);
        fill(core);
        core.add(capability(u"audio"_s, { u"volume"_s }));
        // Avec les deux de Core : « annule » et l'interface éphémère
        QCOMPARE(core.capabilities().size(), 4);
        QCOMPARE(core.describeCapabilities().size(), 4);
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
