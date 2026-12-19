// Les activités : ce qu'elles gardent des fenêtres, ranger, reprendre, et
// leurs demandes dans Nashi Core

#include "activities.h"
#include "intentengine.h"
#include "language.h"
#include "nashicore.h"

#include <QFile>
#include <QHash>
#include <QRect>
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
    // Les places rendues : identifiant de fenêtre -> place
    QHash<QString, Activities::Item> m_placed;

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
                // Un terminal où un programme tourne encore
                if (pid == 13) {
                    process.argv = { m_dir.filePath(u"nashi-terminal"_s) };
                    process.busy = true;
                }
                // Un éditeur seul dans son processus
                if (pid == 14)
                    process.argv = { m_editor, u"/home/haru/thèse.md"_s };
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
            .place = [this](const QString &id, const Activities::Item &place) { m_placed.insert(id, place); },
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
        m_placed.clear();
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

    void windowsGoBackToTheirPlace()
    {
        const auto placed = [](QVariantMap window, const QRect &rect, bool maximized = false, bool minimized = false) {
            window.insert(u"x"_s, rect.x());
            window.insert(u"y"_s, rect.y());
            window.insert(u"width"_s, rect.width());
            window.insert(u"height"_s, rect.height());
            window.insert(u"maximized"_s, maximized);
            window.insert(u"minimized"_s, minimized);
            window.insert(u"areaX"_s, 0);
            window.insert(u"areaY"_s, 0);
            window.insert(u"areaWidth"_s, 1920);
            window.insert(u"areaHeight"_s, 1080);
            return window;
        };
        m_windows = {
            placed(window(u"a"_s, u"org.nashi.Editor"_s, 10, u"notes.md"_s), { 100, 50, 800, 600 }),
            placed(window(u"d"_s, u"firefox"_s, 20), { 0, 0, 1920, 1080 }, true),
            placed(window(u"c"_s, u"org.nashi.Terminal"_s, 11), { 900, 500, 600, 400 }, false, true),
            placed(window(u"f"_s, u"org.nashi.Web"_s, 30, u"Qt"_s), { 300, 200, 1000, 700 }),
        };
        m_pages = { QVariantMap { { u"title"_s, u"Qt"_s }, { u"url"_s, u"https://doc.qt.io/"_s } } };

        {
            Activities activities(path(), sources());
            activities.start(u"Thèse"_s);
            activities.leave();
        }
        // Gardée sur disque avec les places, puis reprise dans une autre session
        Activities activities(path(), sources());
        const auto kept = activities.activities().first().items;
        QCOMPARE(kept.size(), 4);
        QCOMPARE(kept.at(0).rect, QRect(100, 50, 800, 600));
        QVERIFY(kept.at(1).maximized);
        QVERIFY(kept.at(2).minimized);
        QCOMPARE(kept.at(3).rect, QRect(300, 200, 1000, 700));

        // Une fenêtre restée ouverte n'est pas déplacée
        m_windows = { placed(window(u"old"_s, u"firefox"_s, 40), { 10, 10, 400, 300 }) };
        m_pages.clear();
        activities.resume(u"Thèse"_s);
        // Elles reviennent une à une, avec d'autres identifiants
        m_windows += placed(window(u"a2"_s, u"org.nashi.Editor"_s, 10, u"notes.md"_s), { 0, 0, 640, 480 });
        activities.windowsChanged();
        m_windows += placed(window(u"d2"_s, u"firefox"_s, 21), { 0, 0, 640, 480 });
        m_windows += placed(window(u"c2"_s, u"org.nashi.Terminal"_s, 11), { 0, 0, 640, 480 });
        m_windows += placed(window(u"f2"_s, u"org.nashi.Web"_s, 31, u"Qt"_s), { 0, 0, 640, 480 });
        activities.windowsChanged();
        QVERIFY(!m_placed.contains(u"old"_s));
        QCOMPARE(m_placed.value(u"a2"_s).rect, QRect(100, 50, 800, 600));
        QVERIFY(m_placed.value(u"d2"_s).maximized);
        QVERIFY(m_placed.value(u"c2"_s).minimized);
        QCOMPARE(m_placed.value(u"f2"_s).rect, QRect(300, 200, 1000, 700));
        // Une fois chacune : revoir les fenêtres ne les replace pas
        m_placed.clear();
        activities.windowsChanged();
        QVERIFY(m_placed.isEmpty());
    }

    void offScreenPlaceIsDropped()
    {
        QVariantMap editor = window(u"a"_s, u"org.nashi.Editor"_s, 10, u"notes.md"_s);
        editor.insert(u"x"_s, 3000);
        editor.insert(u"y"_s, 100);
        editor.insert(u"width"_s, 800);
        editor.insert(u"height"_s, 600);
        m_windows = { editor };
        Activities activities(path(), sources());
        activities.start(u"Deux écrans"_s);
        activities.leave();
        m_windows.clear();
        activities.resume(u"Deux écrans"_s);
        // L'écran de droite n'est plus là : la fenêtre reste où elle arrive
        QVariantMap back = window(u"a2"_s, u"org.nashi.Editor"_s, 10, u"notes.md"_s);
        back.insert(u"areaWidth"_s, 1920);
        back.insert(u"areaHeight"_s, 1080);
        m_windows = { back };
        activities.windowsChanged();
        QVERIFY(m_placed.contains(u"a2"_s));
        QVERIFY(!m_placed.value(u"a2"_s).rect.isValid());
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

    void unnamedActivityFollowsTheLanguage()
    {
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        const QString french = u"Activité du %1"_s.arg(QLocale().toString(QDate::currentDate(), u"d MMMM"_s));
        {
            Activities activities(path(), sources());
            activities.start({});
            activities.leave();
            activities.start({});
            QCOMPARE(activities.current(), french + u" (2)"_s);

            // La langue change : le nom donné par Nashi suit (ici sans
            // catalogue : le mois change de langue), l'activité en cours aussi
            QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
            emit Nashi::LanguageNotifier::instance()->changed();
            const QString english = u"Activité du %1"_s.arg(QLocale().toString(QDate::currentDate(), u"d MMMM"_s));
            QVERIFY(english != french);
            QCOMPARE(activities.activities().first().name, english);
            QCOMPARE(activities.current(), english + u" (2)"_s);
        }

        // Relu dans une autre langue : le jour et le numéro, pas le texte
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        Activities again(path(), sources());
        QCOMPARE(again.activities().size(), 2);
        QCOMPARE(again.activities().first().name, french);
        QCOMPARE(again.activities().last().name, french + u" (2)"_s);

        // Renommée par toi : ton nom ne bouge plus
        IntentEngine engine;
        NashiCore core(&engine);
        again.registerIn(core);
        again.resume(french);
        QVERIFY(core.run({ u"activity.rename"_s, u"Thèse"_s }).message.contains(u"Thèse"_s));
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        emit Nashi::LanguageNotifier::instance()->changed();
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        QCOMPARE(again.activities().first().name, u"Thèse"_s);
    }

    void namesFromOlderVersionsStay()
    {
        // Un fichier d'avant : le nom seul, gardé tel quel
        QFile file(path());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"({"current":"","activities":[{"name":"Activité du 3 mars","created":"2026-03-03T10:00:00",)"
                   R"("updated":"2026-03-03T10:00:00","items":[]}]})");
        file.close();
        Activities activities(path(), sources());
        QCOMPARE(activities.activities().first().name, u"Activité du 3 mars"_s);
        QVERIFY(!activities.activities().first().day.isValid());
    }

    // Nashi Spatial, phase 4 : une surface s'endort, son app se ferme, elle revient telle quelle
    void hibernation()
    {
        openDesk();
        m_windows += window(u"busy"_s, u"org.nashi.Terminal"_s, 13);
        m_windows += window(u"h"_s, u"org.nashi.Editor"_s, 14, u"thèse.md"_s);
        QString webKey;
        QString terminalKey;
        {
            Activities activities(path(), sources());
            using Sleep = Activities::Sleep;
            // Ce qui ne saurait pas revenir où on en était reste ouvert
            QCOMPARE(activities.hibernate(u"d"_s), Sleep::Incompatible);   // une autre app
            QCOMPARE(activities.hibernate(u"a"_s), Sleep::Incompatible);   // deux fenêtres, un processus
            QCOMPARE(activities.hibernate(u"g"_s), Sleep::Incompatible);   // pas une vraie app Nashi
            QCOMPARE(activities.hibernate(u"busy"_s), Sleep::Busy);
            QCOMPARE(activities.hibernate(u"inconnue"_s), Sleep::NotFound);
            QVERIFY(m_closed.isEmpty());

            // Une page et un terminal : leur fenêtre se ferme
            QCOMPARE(activities.hibernate(u"f"_s, &webKey), Sleep::Falling);
            QCOMPARE(activities.hibernate(u"c"_s, &terminalKey), Sleep::Falling);
            QCOMPARE(m_closed, (QStringList { u"f"_s, u"c"_s }));
            QVERIFY(!webKey.isEmpty() && webKey != terminalKey);
            // Gardées une fois fermées seulement
            QVERIFY(activities.asleep().isEmpty());
            m_windows.removeIf([](const QVariant &entry) {
                const QString id = entry.toMap().value(u"internalId"_s).toString();
                return id == "f"_L1 || id == "c"_L1;
            });
            activities.windowsChanged();
            QCOMPARE(activities.asleep().size(), 2);

            // Une app qui demande d'enregistrer et qu'on garde ouverte ne dort pas
            QCOMPARE(activities.hibernate(u"h"_s), Sleep::Falling);
            activities.windowsChanged();
            QCOMPARE(activities.asleep().size(), 2);
        }

        // Gardées d'une session à l'autre
        Activities activities(path(), sources());
        const QVariantList asleep = activities.asleep();
        QCOMPARE(asleep.size(), 2);
        QStringList titles;
        for (const QVariant &entry : asleep)
            titles.append(entry.toMap().value(u"title"_s).toString());
        QVERIFY(titles.contains(u"Qt"_s));

        // Réveillées : la page au même endroit, le terminal dans son dossier
        QVERIFY(activities.wake(webKey));
        QCOMPARE(m_opened, QStringList { u"https://doc.qt.io/"_s });
        QCOMPARE(m_scrolls, QList<int> { 1200 });
        QVERIFY(activities.wake(terminalKey));
        QCOMPARE(m_runs.last(),
                 (QStringList { m_dir.filePath(u"nashi-terminal"_s), u"--workdir"_s, u"/home/haru/projets"_s }));
        QVERIFY(activities.asleep().isEmpty());
        QVERIFY(!activities.wake(webKey));
    }

    void hibernationBelongsToTheActivity()
    {
        openDesk();
        Activities activities(path(), sources());
        // Hors activité, puis une activité commence : ce qui dort la rejoint
        activities.hibernate(u"f"_s);
        m_windows.removeIf([](const QVariant &entry) { return entry.toMap().value(u"internalId"_s) == u"f"_s; });
        m_pages.removeFirst();
        activities.windowsChanged();
        QCOMPARE(activities.asleep().size(), 1);
        activities.start(u"Thèse"_s);
        QCOMPARE(activities.asleep().size(), 1);

        // Rangée : ce qui dort part avec elle
        activities.leave();
        QVERIFY(activities.asleep().isEmpty());
        const auto items = activities.activities().first().items;
        QCOMPARE(std::count_if(items.cbegin(), items.cend(), [](const Activities::Item &item) { return item.hibernated; }), 1);

        // Reprise : ce qui était ouvert revient, ce qui dort reste endormi
        m_windows.clear();
        m_pages.clear();
        m_opened.clear();
        activities.resume(u"Thèse"_s);
        QVERIFY(m_opened.isEmpty());
        QCOMPARE(activities.asleep().size(), 1);

        // Réveillée dans l'activité, elle compte de nouveau parmi ce qui est ouvert
        QVERIFY(activities.wake(activities.asleep().first().toMap().value(u"key"_s).toString()));
        QCOMPARE(m_opened, QStringList { u"https://doc.qt.io/"_s });
        const auto after = activities.activities().first().items;
        QVERIFY(std::none_of(after.cbegin(), after.cend(), [](const Activities::Item &item) { return item.hibernated; }));
        QCOMPARE(after.last().url, u"https://doc.qt.io/"_s);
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
