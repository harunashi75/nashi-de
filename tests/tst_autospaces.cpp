#include "autospaces.h"

#include <QSignalSpy>
#include <QTest>

namespace
{

QVariantMap window(const QString &id, const QString &application, const QString &desktop,
    bool tileable = true)
{
    return {
        { QStringLiteral("internalId"), id },
        { QStringLiteral("desktopFileName"), application },
        { QStringLiteral("desktops"), QStringList { desktop } },
        { QStringLiteral("tileable"), tileable },
    };
}

QStringList categories(const QString &application)
{
    if (application == QLatin1String("terminal"))
        return { QStringLiteral("System"), QStringLiteral("TerminalEmulator") };
    if (application == QLatin1String("code"))
        return { QStringLiteral("TextEditor"), QStringLiteral("Development") };
    if (application == QLatin1String("firefox"))
        return { QStringLiteral("Network"), QStringLiteral("WebBrowser") };
    if (application == QLatin1String("files"))
        return { QStringLiteral("System"), QStringLiteral("FileManager") };
    return {};
}

}

class AutoSpacesTest : public QObject
{
    Q_OBJECT

private slots:
    void families()
    {
        QCOMPARE(AutoSpaces::family({ QStringLiteral("Development") }), QStringLiteral("work"));
        QCOMPARE(AutoSpaces::family({ QStringLiteral("AudioVideo") }), QStringLiteral("media"));
        QCOMPARE(AutoSpaces::family({ QStringLiteral("Network"), QStringLiteral("InstantMessaging") }),
            QStringLiteral("chat"));
        QVERIFY(AutoSpaces::family({ QStringLiteral("Settings"), QStringLiteral("AudioVideo") }).isEmpty());
        QVERIFY(AutoSpaces::family({ QStringLiteral("Utility") }).isEmpty());
    }

    void namesTheEmptySpaceThenCreates()
    {
        AutoSpaces spaces(categories);
        QSignalSpy renames(&spaces, &AutoSpaces::renameRequested);
        QSignalSpy creations(&spaces, &AutoSpaces::createRequested);
        QSignalSpy moves(&spaces, &AutoSpaces::moveRequested);
        QSignalSpy removals(&spaces, &AutoSpaces::removeRequested);

        spaces.setSpaces({ QStringLiteral("a") }, { QStringLiteral("Workspace 1") }, 0);
        spaces.setWindows({});
        spaces.setWindows({ window("t", "terminal", "a") });

        QCOMPARE(renames.size(), 1);
        QCOMPARE(renames.last().at(1).toString(), AutoSpaces::label("work"));
        QCOMPARE(creations.size(), 0);

        spaces.setSpaces({ QStringLiteral("a") }, { AutoSpaces::label("work") }, 0);

        // Même famille : reste là
        spaces.setWindows({ window("t", "terminal", "a"), window("c", "code", "a") });
        QCOMPARE(creations.size(), 0);

        // Fichiers : reste là
        spaces.setWindows({ window("t", "terminal", "a"), window("f", "files", "a") });
        QCOMPARE(creations.size(), 0);

        spaces.setWindows({ window("t", "terminal", "a"), window("w", "firefox", "a") });
        QCOMPARE(creations.size(), 1);
        QCOMPARE(creations.last().at(0).toString(), QStringLiteral("Web"));

        spaces.setSpaces({ "a", "b" }, { AutoSpaces::label("work"), "Web" }, 0);
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.last().at(1).toString(), QStringLiteral("b"));
        // La fenêtre est en route : l'espace n'est pas vide
        QCOMPARE(removals.size(), 0);

        spaces.setSpaces({ "a", "b" }, { AutoSpaces::label("work"), "Web" }, 1);
        spaces.setWindows({ window("t", "terminal", "a"), window("w", "firefox", "b") });
        QCOMPARE(removals.size(), 0);

        // Fenêtre fermée : l'espace reste tant qu'on y est
        spaces.setWindows({ window("t", "terminal", "a") });
        QCOMPARE(removals.size(), 0);

        spaces.setSpaces({ "a", "b" }, { AutoSpaces::label("work"), "Web" }, 0);
        QCOMPARE(removals.size(), 1);
        QCOMPARE(removals.last().at(0).toInt(), 1);

        spaces.setSpaces({ "a" }, { AutoSpaces::label("work") }, 0);
        QCOMPARE(spaces.managed().size(), 1);
    }

    void leavesTheUsersSpacesAlone()
    {
        AutoSpaces spaces(categories);
        QSignalSpy renames(&spaces, &AutoSpaces::renameRequested);
        QSignalSpy creations(&spaces, &AutoSpaces::createRequested);
        QSignalSpy moves(&spaces, &AutoSpaces::moveRequested);
        QSignalSpy removals(&spaces, &AutoSpaces::removeRequested);

        // Une fenêtre déjà là au démarrage n'est pas rangée
        spaces.setSpaces({ "a", "b" }, { "projet", "web" }, 0);
        spaces.setWindows({ window("t", "terminal", "a") });
        QCOMPARE(creations.size() + moves.size() + renames.size(), 0);

        // Un espace nommé « web » par l'utilisateur sert tel quel
        spaces.setWindows({ window("t", "terminal", "a"), window("w", "firefox", "a") });
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.last().at(1).toString(), QStringLiteral("b"));
        QVERIFY(spaces.managed().isEmpty());
        QCOMPARE(removals.size(), 0);

        // Un dialogue reste où il est
        spaces.setWindows({ window("t", "terminal", "a"), window("d", "firefox", "a", false) });
        QCOMPARE(moves.size(), 1);
    }

    void forgetsARenamedSpace()
    {
        AutoSpaces spaces(categories);
        QSignalSpy removals(&spaces, &AutoSpaces::removeRequested);

        spaces.setManaged({ { "b", QVariantMap { { "family", "web" }, { "name", "Web" } } } });
        spaces.setSpaces({ "a", "b" }, { "Espace 1", "Veille" }, 0);
        spaces.setWindows({});

        QVERIFY(spaces.managed().isEmpty());
        QCOMPARE(removals.size(), 0);
    }

    void doesNothingWhenDisabled()
    {
        AutoSpaces spaces(categories);
        QSignalSpy renames(&spaces, &AutoSpaces::renameRequested);

        spaces.setEnabled(false);
        spaces.setSpaces({ "a" }, { "Espace 1" }, 0);
        spaces.setWindows({});
        spaces.setWindows({ window("t", "terminal", "a") });
        spaces.setEnabled(true);
        spaces.setWindows({ window("t", "terminal", "a") });

        QCOMPARE(renames.size(), 0);
    }
};

QTEST_GUILESS_MAIN(AutoSpacesTest)

#include "tst_autospaces.moc"
