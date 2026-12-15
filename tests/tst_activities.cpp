// Les activités : ce qu'elles gardent des fenêtres, ranger, reprendre, et
// leurs demandes dans Nashi Core

#include "activities.h"
#include "intentengine.h"
#include "nashicore.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

QVariantMap window(const QString &id, const QString &app, qint64 pid, const QString &title = {})
{
    return { { u"internalId"_s, id }, { u"desktopFileName"_s, app }, { u"resourceClass"_s, QString() },
             { u"title"_s, title }, { u"pid"_s, QString::number(pid) } };
}

}

class TestActivities : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString m_editor;

    // Le bureau imité : ses fenêtres, ses pages, et ce qu'on lui a demandé
    QVariantList m_windows;
    QVariantList m_pages;
    QStringList m_closed;
    QStringList m_launched;
    QStringList m_opened;
    QList<int> m_scrolls;
    QList<QStringList> m_runs;

    Activities::Sources sources()
    {
        return {
            .windows = [this] { return m_windows; },
            .process = [this](qint64 pid) {
                Activities::Process process;
                if (pid == 10)
                    process.argv = { m_editor, u"/home/haru/notes.md"_s };
                if (pid == 11) {
                    process.argv = { m_dir.filePath(u"nashi-terminal"_s) };
                    process.childDirectory = u"/home/haru/projets"_s;
                }
                if (pid == 12)
                    process.argv = { u"/usr/bin/sh"_s, u"-c"_s, u"rm -rf ~"_s };
                return process;
            },
            .pages = [this] { return m_pages; },
            .openPage = [this](const QString &url, int scroll) {
                m_opened.append(url);
                m_scrolls.append(scroll);
            },
            .launchApp = [this](const QString &id) { m_launched.append(id); },
            .run = [this](const QString &program, const QStringList &arguments) {
                m_runs.append(QStringList { program } + arguments);
                return true;
            },
            .closeWindow = [this](const QString &id) { m_closed.append(id); },
        };
    }

    QString path() const { return m_dir.filePath(u"activities.json"_s); }

    void openDesk()
    {
        m_windows = {
            window(u"a"_s, u"org.nashi.Editor"_s, 10, u"notes.md"_s),
            window(u"b"_s, u"org.nashi.Editor"_s, 10, u"autre.md"_s),
            window(u"c"_s, u"org.nashi.Terminal"_s, 11),
            window(u"d"_s, u"firefox"_s, 20),
            window(u"e"_s, u"firefox"_s, 20),
            window(u"f"_s, u"org.nashi.Web"_s, 30, u"Qt"_s),
            // Une app Nashi imitée par un autre programme : relancée par son .desktop
            window(u"g"_s, u"org.nashi.Notes"_s, 12),
        };
        m_pages = {
            QVariantMap { { u"title"_s, u"Qt"_s }, { u"url"_s, u"https://doc.qt.io/"_s }, { u"scroll"_s, 1200 } },
            QVariantMap { { u"title"_s, u"Vide"_s }, { u"url"_s, u"about:blank"_s } },
        };
    }

private slots:
    void init()
    {
        QFile::remove(path());
        m_windows.clear();
        m_pages.clear();
        m_closed.clear();
        m_launched.clear();
        m_opened.clear();
        m_scrolls.clear();
        m_runs.clear();
        for (const QString &name : { u"nashi-editor"_s, u"nashi-terminal"_s }) {
            QFile program(m_dir.filePath(name));
            QVERIFY(program.open(QIODevice::WriteOnly));
            program.write("#!/bin/sh\n");
            program.close();
            program.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        }
        m_editor = m_dir.filePath(u"nashi-editor"_s);
    }

    void snapshotKeepsAppsFilesAndPages()
    {
        openDesk();
        Activities activities(path(), sources());
        const auto items = activities.snapshot();
        QCOMPARE(items.size(), 5);
        // L'éditeur une fois, avec son fichier
        QCOMPARE(items.at(0).app, u"org.nashi.Editor"_s);
        QCOMPARE(items.at(0).program, m_editor);
        QCOMPARE(items.at(0).arguments, QStringList { u"/home/haru/notes.md"_s });
        // Le terminal dans le dossier de son shell
        QCOMPARE(items.at(1).arguments, (QStringList { u"--workdir"_s, u"/home/haru/projets"_s }));
        // Une autre app : une seule fois, par son .desktop
        QCOMPARE(items.at(2).app, u"firefox"_s);
        QVERIFY(items.at(2).program.isEmpty());
        // Pas de ligne de commande qui ne soit pas une app Nashi
        QCOMPARE(items.at(3).app, u"org.nashi.Notes"_s);
        QVERIFY(items.at(3).program.isEmpty());
        // Les pages, pas la fenêtre de Nashi Web
        QCOMPARE(items.at(4).kind, u"web"_s);
        QCOMPARE(items.at(4).url, u"https://doc.qt.io/"_s);
    }

    void leaveAndResume()
    {
        openDesk();
        {
            Activities activities(path(), sources());
            activities.start(u"Lecture"_s);
            QCOMPARE(activities.current(), u"Lecture"_s);
            // Le fichier n'est lisible que par l'utilisateur
            QVERIFY(!(QFile::permissions(path())
                & (QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ReadOther | QFileDevice::WriteOther)));
            activities.leave();
            QVERIFY(activities.current().isEmpty());
            // Ranger ferme tout et propose de reprendre
            QCOMPARE(m_closed.size(), m_windows.size());
            QCOMPARE(activities.proposal(), u"Lecture"_s);
            QCOMPARE(activities.list().size(), 1);
            QCOMPARE(activities.list().first().toMap().value(u"count"_s).toInt(), 5);

            m_windows.clear();
            m_pages.clear();
            activities.resume(u"lect"_s);
            QCOMPARE(activities.current(), u"Lecture"_s);
            QVERIFY(activities.proposal().isEmpty());
        }
        QCOMPARE(m_runs.size(), 2);
        QCOMPARE(m_runs.first(), (QStringList { m_editor, u"/home/haru/notes.md"_s }));
        QCOMPARE(m_launched, (QStringList { u"firefox"_s, u"org.nashi.Notes"_s }));
        QCOMPARE(m_opened, QStringList { u"https://doc.qt.io/"_s });
        // Au même endroit dans la page, gardé d'une session à l'autre
        QCOMPARE(m_scrolls, QList<int> { 1200 });

        // La session s'arrête au milieu : la suivante propose de reprendre
        Activities next(path(), sources());
        QVERIFY(next.current().isEmpty());
        QCOMPARE(next.proposal(), u"Lecture"_s);
        next.later();
        QVERIFY(next.proposal().isEmpty());
    }

    void switchingKeepsTheFirst()
    {
        openDesk();
        Activities activities(path(), sources());
        activities.start(u"Lecture"_s);
        activities.start(u"Musique"_s);
        QCOMPARE(activities.current(), u"Musique"_s);
        // Les fenêtres de « Lecture » sont rangées avec elle
        QCOMPARE(m_closed.size(), m_windows.size());
        QCOMPARE(activities.activities().first().items.size(), 5);
        // Un nom déjà pris : on la reprend au lieu d'en créer une autre
        activities.start(u"lecture"_s);
        QCOMPARE(activities.current(), u"Lecture"_s);
        QCOMPARE(activities.activities().size(), 2);
    }

    void emptyDeskIsNotKept()
    {
        openDesk();
        Activities activities(path(), sources());
        activities.start(u"Lecture"_s);
        activities.leave();
        // Tout fermé (fin de session) : l'activité garde ce qu'elle avait
        m_windows.clear();
        m_pages.clear();
        activities.resume(u"Lecture"_s);
        activities.leave();
        QCOMPARE(activities.activities().first().items.size(), 5);
    }

    void unnamedActivity()
    {
        Activities activities(path(), sources());
        activities.start({});
        QVERIFY(activities.current().startsWith(u"Activité du "_s));
        activities.leave();
        activities.start({});
        QVERIFY(activities.current().endsWith(u"(2)"_s));
    }

    void coreRequests()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        openDesk();
        Activities activities(path(), sources());
        activities.registerIn(core);

        QVERIFY(!core.request(u"activity.new"_s, u"Thèse"_s).value(u"failed"_s).toBool());
        QCOMPARE(activities.current(), u"Thèse"_s);
        // La liste propose de ranger celle en cours
        const QVariantList rows = core.answers(u"activity.list"_s);
        QCOMPARE(rows.first().toMap().value(u"kind"_s).toString(), u"activity.leave"_s);

        QVERIFY(!core.request(u"activity.rename"_s, u"Mémoire"_s).value(u"failed"_s).toBool());
        QCOMPARE(activities.current(), u"Mémoire"_s);
        core.request(u"activity.leave"_s, {});
        QVERIFY(activities.current().isEmpty());

        // Taper le début d'un nom propose de la reprendre
        const QVariantList suggested = core.suggestions(u"memo"_s);
        QVERIFY(!suggested.isEmpty());
        QCOMPARE(suggested.first().toMap().value(u"kind"_s).toString(), u"activity.open"_s);
        QCOMPARE(core.suggestions(u"reprends mém"_s).first().toMap().value(u"value"_s).toString(), u"Mémoire"_s);

        // Oublier demande un oui
        QVERIFY(core.request(u"activity.forget"_s, u"Mémoire"_s).value(u"confirm"_s).toBool());
        QCOMPARE(activities.activities().size(), 1);
        core.request(u"activity.forget"_s, u"Mémoire"_s, true);
        QVERIFY(activities.activities().isEmpty());

        QVERIFY(core.request(u"activity.open"_s, u"Inconnue"_s).value(u"failed"_s).toBool());
        QVERIFY(core.request(u"activity.leave"_s, {}).value(u"failed"_s).toBool());
    }
};

QTEST_GUILESS_MAIN(TestActivities)
#include "tst_activities.moc"
