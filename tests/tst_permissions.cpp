// Permissions de Nashi Core : qui appelle, ce que l'utilisateur lui permet,
// et org.nashi.Core qui attend sa réponse.

#include "caller.h"
#include "journal.h"
#include "coreservice.h"
#include "intentengine.h"
#include "nashicore.h"
#include "permissions.h"
#include "permissionstore.h"

#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

class TestPermissions : public QObject
{
    Q_OBJECT

    IntentEngine m_engine;
    QStringList m_done;

    Capability capability(const QString &id, const QStringList &kinds, const QStringList &sensitive = {},
                          const QStringList &whenCorrected = {})
    {
        Capability result;
        result.id = id;
        result.title = id.toUpper();
        result.kinds = kinds;
        result.sensitive = sensitive;
        result.sensitiveWhenCorrected = whenCorrected;
        result.question = [](const Intent &intent) { return u"Faire %1 ? (oui / non)"_s.arg(intent.kind); };
        result.run = [this](const Intent &intent) {
            m_done.append(intent.kind + u':' + intent.value);
            return ActionResult { u"fait "_s + intent.kind };
        };
        return result;
    }

    void fill(NashiCore &core)
    {
        core.add(capability(u"audio"_s, { u"volume"_s }));
        core.add(capability(u"session"_s, { u"session."_s }, { u"session.poweroff"_s }, { u"session."_s }));
        core.add(capability(u"apps"_s, { u"app.close"_s }, {}, { u"app.close"_s }));
    }

    static Caller other(const QString &program = u"/usr/bin/autre"_s)
    {
        Caller caller;
        caller.program = program;
        caller.name = QFileInfo(program).fileName();
        return caller;
    }

    // Une fausse entrée de /proc : exe, cmdline et cwd
    static void fakeProcess(const QString &root, qint64 pid, const QString &exe, const QStringList &arguments,
                            const QString &cwd = u"/home/moi"_s)
    {
        const QString base = u"%1/%2"_s.arg(root, QString::number(pid));
        QVERIFY(QDir().mkpath(base));
        QVERIFY(QFile::link(exe, base + u"/exe"_s));
        QVERIFY(QFile::link(cwd, base + u"/cwd"_s));
        QFile cmdline(base + u"/cmdline"_s);
        QVERIFY(cmdline.open(QIODevice::WriteOnly));
        for (const QString &argument : arguments)
            cmdline.write(argument.toLocal8Bit() + '\0');
    }

private slots:
    void init() { m_done.clear(); }

    void store_allows_revokes_and_lists()
    {
        QTemporaryDir dir;
        PermissionStore store(dir.filePath(u"sub/permissions.json"_s));
        QVERIFY(!store.allowed(u"/usr/bin/foo"_s, u"session"_s));
        QVERIFY(store.allow(u"/usr/bin/foo"_s, u"foo"_s, u"session"_s, u"Session"_s));
        QVERIFY(store.allow(u"/usr/bin/foo"_s, u"foo"_s, u"apps"_s, u"Applications"_s));
        QVERIFY(store.allow(u"/usr/bin/bar"_s, u"bar"_s, u"session"_s, u"Session"_s));
        // Deux fois la même : rien de plus
        QVERIFY(store.allow(u"/usr/bin/foo"_s, u"foo"_s, u"session"_s, u"Session"_s));

        // Relu depuis le fichier, comme Réglages
        PermissionStore again(store.path());
        QVERIFY(again.allowed(u"/usr/bin/foo"_s, u"session"_s));
        QVERIFY(!again.allowed(u"/usr/bin/foo"_s, u"web"_s));
        QVERIFY(!again.allowed(u"/usr/bin/baz"_s, u"session"_s));
        const QVariantList programs = again.programs();
        QCOMPARE(programs.size(), 2);
        QCOMPARE(programs.first().toMap().value(u"name"_s).toString(), u"bar"_s);
        QCOMPARE(programs.last().toMap().value(u"grants"_s).toList().size(), 2);

        QVERIFY(again.revoke(u"/usr/bin/foo"_s, u"session"_s));
        QVERIFY(!store.allowed(u"/usr/bin/foo"_s, u"session"_s));
        QVERIFY(store.allowed(u"/usr/bin/foo"_s, u"apps"_s));
        // Sans capacité : tout ce qu'il avait, et il disparaît de la liste
        QVERIFY(store.revoke(u"/usr/bin/foo"_s));
        QCOMPARE(store.programs().size(), 1);
    }

    void caller_from_proc()
    {
        QTemporaryDir root;
        fakeProcess(root.path(), 10, u"/usr/bin/discord"_s, { u"discord"_s, u"--start-minimized"_s });
        fakeProcess(root.path(), 11, u"/usr/bin/python3.14"_s, { u"python3"_s, u"-u"_s, u"outils/eteindre.py"_s });
        fakeProcess(root.path(), 12, u"/usr/bin/python3.14"_s, { u"python3"_s, u"-m"_s, u"monmodule"_s });
        fakeProcess(root.path(), 13, u"/usr/bin/bash"_s, { u"bash"_s, u"-c"_s, u"gdbus call …"_s });
        fakeProcess(root.path(), 14, u"/usr/local/bin/nashi-airi (deleted)"_s, { u"nashi-airi"_s });

        Caller binary = Caller::fromProcess(10, root.path());
        QCOMPARE(binary.program, u"/usr/bin/discord"_s);
        QCOMPARE(binary.name, u"discord"_s);
        QVERIFY(!binary.trusted);

        // Un script : c'est lui, pas python, qu'on identifie
        Caller script = Caller::fromProcess(11, root.path());
        QCOMPARE(script.program, u"/home/moi/outils/eteindre.py"_s);
        QCOMPARE(script.name, u"eteindre.py"_s);

        Caller module = Caller::fromProcess(12, root.path());
        QCOMPARE(module.program, u"/usr/bin/python3.14 -m monmodule"_s);
        QCOMPARE(module.name, u"monmodule"_s);

        QCOMPARE(Caller::fromProcess(13, root.path()).program, u"/usr/bin/bash -c"_s);

        // Mis à jour pendant qu'il tourne : toujours le même programme
        Caller updated = Caller::fromProcess(14, root.path());
        QCOMPARE(updated.program, u"/usr/local/bin/nashi-airi"_s);
        QVERIFY(updated.isOneOf({ u"/usr/bin/nashi-airi"_s, u"/usr/local/bin/nashi-airi"_s }));
        QVERIFY(!binary.isOneOf({ u"/usr/local/bin/nashi-airi"_s }));

        QVERIFY(!Caller::fromProcess(99, root.path()).known());
    }

    void trusted_and_harmless_requests_run_at_once()
    {
        QTemporaryDir dir;
        NashiCore core(&m_engine);
        fill(core);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);

        QVariantMap result;
        Caller airi = other(u"/usr/bin/nashi-airi"_s);
        airi.trusted = true;
        permissions.run(airi, { u"session.poweroff"_s, {} }, true, [&](const QVariantMap &map) { result = map; });
        QCOMPARE(m_done, QStringList { u"session.poweroff:"_s });
        QVERIFY(!permissions.asking());

        // Un composant de Nashi sans son « oui » : la question lui revient
        permissions.run(airi, { u"session.poweroff"_s, {} }, false, [&](const QVariantMap &map) { result = map; });
        QVERIFY(result.value(u"confirm"_s).toBool());
        QVERIFY(!permissions.asking());

        m_done.clear();
        permissions.run(other(), { u"volume"_s, u"30"_s }, false, [&](const QVariantMap &map) { result = map; });
        QCOMPARE(m_done, QStringList { u"volume:30"_s });
        QVERIFY(!permissions.asking());
    }

    // Du code sans fichier : « toujours » vaudrait pour n'importe quel code
    void inline_code_is_never_remembered()
    {
        QTemporaryDir root;
        const QString script = root.filePath(u"script.sh"_s);
        QFile file(script);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        const QString bash = u"/usr/bin/bash"_s;
        fakeProcess(root.path(), 20, bash, { u"bash"_s, u"-c"_s, u"code"_s });
        fakeProcess(root.path(), 21, bash, { u"bash"_s, u"-lc"_s, u"code"_s });
        fakeProcess(root.path(), 22, bash, { u"bash"_s });
        fakeProcess(root.path(), 23, u"/usr/bin/python3.14"_s, { u"python3"_s, u"-m"_s, u"module"_s });
        fakeProcess(root.path(), 24, u"/usr/bin/node"_s, { u"node"_s, u"--eval=code"_s });
        fakeProcess(root.path(), 25, bash, { u"bash"_s, script });
        fakeProcess(root.path(), 26, u"/usr/bin/discord"_s, { u"discord"_s });
        for (qint64 pid = 20; pid <= 24; ++pid)
            QVERIFY2(!Caller::fromProcess(pid, root.path()).lasting, qPrintable(QString::number(pid)));
        QCOMPARE(Caller::fromProcess(21, root.path()).program, u"/usr/bin/bash -lc"_s);
        QVERIFY(Caller::fromProcess(25, root.path()).lasting);
        QVERIFY(Caller::fromProcess(26, root.path()).lasting);

        QTemporaryDir dir;
        NashiCore core(&m_engine);
        fill(core);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);
        const Caller code = Caller::fromProcess(20, root.path());
        // Un « toujours » d'avant ne compte plus
        QVERIFY(store.allow(code.program, code.name, u"session"_s, u"SESSION"_s));
        permissions.run(code, { u"session.poweroff"_s, {} }, false, [](const QVariantMap &) {});
        QVERIFY(permissions.asking());
        QVERIFY(!permissions.lasting());
        QVERIFY(store.revoke(code.program));
        // « Toujours » n'est qu'une fois
        permissions.answer(Permissions::Always);
        QCOMPARE(m_done, QStringList { u"session.poweroff:"_s });
        QVERIFY(store.programs().isEmpty());
    }

    // Tout ce que Nashi sait faire, sans que la capacité déclare rien de
    // sensible : seule la liste ci-dessous passe. L'allonger, c'est décider
    // qu'un programme inconnu peut le faire sans que l'utilisateur le sache
    void everything_else_asks()
    {
        const QStringList free {
            u"volume"_s, u"volume.up"_s, u"volume.down"_s, u"mute.on"_s, u"mute.off"_s, u"mic.off"_s,
            u"brightness"_s, u"brightness.up"_s, u"brightness.down"_s,
            u"theme.dark"_s, u"theme.light"_s, u"theme.auto"_s, u"accent"_s,
            u"nightlight.on"_s, u"nightlight.off"_s,
            u"playpause"_s, u"media.play"_s, u"media.pause"_s, u"media.next"_s, u"media.previous"_s,
            u"time"_s, u"calculate"_s,
            u"app.open"_s, u"settings.page"_s, u"store.open"_s, u"store.find"_s, u"store.show.id"_s,
        };
        QStringList kinds = Journal::describedKinds();
        QVERIFY(kinds.size() > 100);
        // Ce qui n'est pas au journal : lire, annuler, et une demande à venir
        kinds += QStringList { u"undo"_s, u"memory.when"_s, u"memory.find"_s, u"note.list"_s, u"note.find"_s,
            u"journal.show"_s, u"agenda"_s, u"files.find"_s, u"photos.recent"_s, u"activity.list"_s,
            u"object.show"_s, u"app.id"_s, u"wifi"_s, u"volume.nouveau"_s, u"store.nouveau"_s };
        kinds += free;
        kinds.removeDuplicates();

        QTemporaryDir dir;
        NashiCore core(&m_engine);
        // « undo » : la capacité de Core, remplacée ici
        core.add(capability(u"core.context"_s, { u"undo"_s }));
        kinds.removeAll(u"undo"_s);
        core.add(capability(u"tout"_s, kinds));
        kinds.append(u"undo"_s);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);
        for (const QString &kind : std::as_const(kinds)) {
            m_done.clear();
            permissions.run(other(), { kind, u"x"_s }, true, [](const QVariantMap &) {});
            QVERIFY2(permissions.asking() != free.contains(kind), qPrintable(kind));
            QVERIFY2(m_done.isEmpty() != free.contains(kind), qPrintable(kind));
            if (permissions.asking()) {
                QVERIFY2(!permissions.action().isEmpty(), qPrintable(kind));
                permissions.answer(Permissions::Deny);
                QVERIFY2(m_done.isEmpty(), qPrintable(kind));
            }
        }
    }

    // La question dit ce qui est demandé, pas ce qu'une autre demande de la
    // même capacité ferait
    void the_question_names_the_request()
    {
        QTemporaryDir dir;
        NashiCore core(&m_engine);
        Capability objects = capability(u"objects"_s, { u"object."_s }, { u"object.trash"_s });
        objects.question = [](const Intent &) { return u"Mettre à la corbeille ?"_s; };
        core.add(objects);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);

        const auto ask = [&](const QString &kind, const QString &value) {
            permissions.run(other(), { kind, value }, false, [](const QVariantMap &) {});
        };
        ask(u"object.trash"_s, u"/home/moi/a.txt"_s);
        QCOMPARE(permissions.action(), u"Mettre à la corbeille ?"_s);
        permissions.answer(Permissions::Deny);

        ask(u"object.rename"_s, u"/home/moi/a.txt"_s);
        QVERIFY(permissions.action().contains(u"a.txt"_s));
        QVERIFY(!permissions.action().contains(u"corbeille"_s));
        permissions.answer(Permissions::Deny);

        // Les deux chemins se voient, sur une ligne, sans caractère invisible
        ask(u"object.restore"_s, u"/home/moi/a\n/home/moi/\u202Eb"_s);
        QCOMPARE(permissions.detail(), u"object.restore /home/moi/a /home/moi/b"_s);
        permissions.answer(Permissions::Deny);
        // Une longue valeur ne cache pas sa fin
        ask(u"object.restore"_s, QString(2000, u'a') + u"\n/home/moi/fin"_s);
        QVERIFY(permissions.detail().endsWith(u"/home/moi/fin"_s));
        QVERIFY(permissions.detail().size() < 400);
        permissions.answer(Permissions::Deny);
        QVERIFY(m_done.isEmpty());
    }

    void others_wait_for_the_user()
    {
        QTemporaryDir dir;
        NashiCore core(&m_engine);
        fill(core);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);
        QSignalSpy changed(&permissions, &Permissions::changed);

        // Son propre « oui » ne compte pas
        QVariantMap result;
        bool answered = false;
        permissions.run(other(), { u"session.poweroff"_s, {} }, true, [&](const QVariantMap &map) {
            result = map;
            answered = true;
        });
        QVERIFY(!answered);
        QVERIFY(m_done.isEmpty());
        QVERIFY(permissions.asking());
        QCOMPARE(permissions.program(), u"autre"_s);
        QCOMPARE(permissions.programPath(), u"/usr/bin/autre"_s);
        QCOMPARE(permissions.action(), u"Faire session.poweroff ?"_s);
        QCOMPARE(permissions.capability(), u"SESSION"_s);
        QVERIFY(changed.count() > 0);

        permissions.answer(Permissions::Deny);
        QVERIFY(answered);
        QVERIFY(result.value(u"denied"_s).toBool());
        QVERIFY(result.value(u"failed"_s).toBool());
        QVERIFY(m_done.isEmpty());
        QVERIFY(!permissions.asking());

        // Une fois : fait, mais la question reviendra
        permissions.run(other(), { u"session.poweroff"_s, {} }, false, [&](const QVariantMap &map) { result = map; });
        permissions.answer(Permissions::Once);
        QCOMPARE(m_done, QStringList { u"session.poweroff:"_s });
        QVERIFY(!result.value(u"failed"_s).toBool());
        QVERIFY(!store.allowed(u"/usr/bin/autre"_s, u"session"_s));
        permissions.run(other(), { u"session.poweroff"_s, {} }, false, [&](const QVariantMap &map) { result = map; });
        QVERIFY(permissions.asking());

        // Toujours : retenu pour ce programme et cette capacité seulement
        permissions.answer(Permissions::Always);
        QCOMPARE(m_done.size(), 2);
        QVERIFY(store.allowed(u"/usr/bin/autre"_s, u"session"_s));
        permissions.run(other(), { u"session.logout"_s, {} }, false, [&](const QVariantMap &map) { result = map; });
        QVERIFY(!permissions.asking());
        QCOMPARE(m_done.last(), u"session.logout:"_s);
        permissions.run(other(u"/usr/bin/troisieme"_s), { u"session.poweroff"_s, {} }, false,
            [&](const QVariantMap &map) { result = map; });
        QVERIFY(permissions.asking());
        permissions.answer(Permissions::Deny);
    }

    void uncertain_kinds_need_the_user_too()
    {
        QTemporaryDir dir;
        NashiCore core(&m_engine);
        fill(core);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);

        // Fermer une application : demandé par la barre, ça part ; par un
        // autre programme, ça attend l'accord
        QVariantMap result;
        permissions.run(other(), { u"app.close"_s, u"firefox"_s }, false, [&](const QVariantMap &map) { result = map; });
        QVERIFY(permissions.asking());
        QCOMPARE(permissions.action(), u"Faire app.close ?"_s);
        permissions.answer(Permissions::Deny);
        QVERIFY(m_done.isEmpty());

        // Programme inconnu : refusé sans question
        permissions.run(Caller(), { u"app.close"_s, u"firefox"_s }, false, [&](const QVariantMap &map) { result = map; });
        QVERIFY(!permissions.asking());
        QVERIFY(result.value(u"denied"_s).toBool());
    }

    void questions_queue_and_expire()
    {
        QTemporaryDir dir;
        NashiCore core(&m_engine);
        fill(core);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);

        QStringList order;
        permissions.run(other(u"/usr/bin/un"_s), { u"session.poweroff"_s, {} }, false,
            [&](const QVariantMap &map) { order.append(u"un:"_s + map.value(u"failed"_s).toString()); });
        permissions.run(other(u"/usr/bin/deux"_s), { u"session.reboot"_s, {} }, false,
            [&](const QVariantMap &map) { order.append(u"deux:"_s + map.value(u"failed"_s).toString()); });
        QCOMPARE(permissions.program(), u"un"_s);
        QCOMPARE(permissions.waiting(), 1);
        permissions.answer(Permissions::Once);
        QCOMPARE(permissions.program(), u"deux"_s);
        QCOMPARE(permissions.waiting(), 0);

        // Sans réponse : non
        permissions.setTimeout(50);
        permissions.run(other(u"/usr/bin/trois"_s), { u"session.poweroff"_s, {} }, false,
            [&](const QVariantMap &map) { order.append(u"trois:"_s + map.value(u"failed"_s).toString()); });
        permissions.answer(Permissions::Deny);
        QTRY_VERIFY(!permissions.asking());
        QCOMPARE(order, (QStringList { u"un:false"_s, u"deux:true"_s, u"trois:true"_s }));
        QCOMPARE(m_done, QStringList { u"session.poweroff:"_s });
    }

    // Bout à bout : un autre programme appelle org.nashi.Core par D-Bus et
    // reçoit sa réponse quand l'utilisateur a répondu
    void dbus_reply_waits_for_the_user()
    {
        const QString gdbus = QStandardPaths::findExecutable(u"gdbus"_s);
        if (gdbus.isEmpty() || !QDBusConnection::sessionBus().isConnected())
            QSKIP("gdbus ou bus de session absent");

        QTemporaryDir dir;
        NashiCore core(&m_engine);
        fill(core);
        PermissionStore store(dir.filePath(u"p.json"_s));
        Permissions permissions(&core, &store);
        CoreService service(&core, &permissions, { u"/nulle/part/nashi-airi"_s });
        QVERIFY(service.publish());

        const auto call = [&gdbus](const QString &method, const QStringList &arguments) {
            auto *process = new QProcess;
            process->start(gdbus, QStringList { u"call"_s, u"--session"_s, u"--timeout"_s, u"20"_s,
                u"--dest"_s, u"org.nashi.Core"_s, u"--object-path"_s, u"/org/nashi/Core"_s,
                u"--method"_s, u"org.nashi.Core."_s + method } + arguments);
            return process;
        };

        // « confirmed » vrai, mais c'est l'utilisateur qui décide
        QProcess *poweroff = call(u"Run"_s, { u"session.poweroff"_s, u""_s, u"false"_s, u"true"_s });
        QTRY_VERIFY(permissions.asking());
        QCOMPARE(permissions.programPath(), QFileInfo(gdbus).canonicalFilePath());
        QVERIFY(m_done.isEmpty());
        QCOMPARE(poweroff->state(), QProcess::Running);
        permissions.answer(Permissions::Deny);
        QTRY_COMPARE(poweroff->state(), QProcess::NotRunning);
        QVERIFY(QString::fromUtf8(poweroff->readAllStandardOutput()).contains(u"'denied': <true>"_s));
        QVERIFY(m_done.isEmpty());
        delete poweroff;

        QProcess *again = call(u"Run"_s, { u"session.poweroff"_s, u""_s, u"false"_s, u"false"_s });
        QTRY_VERIFY(permissions.asking());
        permissions.answer(Permissions::Once);
        QTRY_COMPARE(again->state(), QProcess::NotRunning);
        QVERIFY(QString::fromUtf8(again->readAllStandardOutput()).contains(u"fait session.poweroff"_s));
        QCOMPARE(m_done, QStringList { u"session.poweroff:"_s });
        delete again;

        // Sans danger : tout de suite
        QProcess *volume = call(u"Run"_s, { u"volume"_s, u"30"_s, u"false"_s, u"false"_s });
        QTRY_COMPARE(volume->state(), QProcess::NotRunning);
        QCOMPARE(m_done.last(), u"volume:30"_s);
        delete volume;

        // La conversation est réservée à Nashi
        QProcess *answer = call(u"Answer"_s, { u"true"_s });
        QTRY_COMPARE(answer->state(), QProcess::NotRunning);
        QVERIFY(QString::fromUtf8(answer->readAllStandardOutput()).contains(u"'denied': <true>"_s));
        delete answer;
    }
};

QTEST_GUILESS_MAIN(TestPermissions)
#include "tst_permissions.moc"
