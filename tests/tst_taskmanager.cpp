// Tests de TaskManager : correspondance fenêtres / applications (points
// du dock, sélecteur de fenêtres) et commandes envoyées au pont KWin.

#include "taskmanager.h"

#include <QSignalSpy>
#include <QTest>

namespace
{
QVariantMap window(
    const QString &id,
    const QString &desktopFileName,
    const QString &resourceClass,
    bool active = false
)
{
    return {
        { "internalId", id },
        { "desktopFileName", desktopFileName },
        { "resourceClass", resourceClass },
        { "title", id },
        { "active", active },
        { "minimized", false },
    };
}

// Bureau typique : deux Konsole (dont l'active), un Dolphin, et une
// application sans fichier .desktop reconnue par sa classe.
QVariantList desktop()
{
    return {
        window("{k1}", "org.kde.konsole", "konsole", true),
        window("{d1}", "org.kde.dolphin", "dolphin"),
        window("{k2}", "org.kde.konsole", "konsole"),
        window("{s1}", "", "steam"),
    };
}

QStringList ids(const QVariantList &windows)
{
    QStringList result;

    for (const QVariant &w : windows)
        result << w.toMap().value("internalId").toString();

    return result;
}
}

class TestTaskManager : public QObject
{
    Q_OBJECT

private slots:
    void setWindowsNotifies()
    {
        TaskManager tasks;
        QSignalSpy changed(&tasks, &TaskManager::windowsChanged);

        tasks.setWindows(desktop());

        QCOMPARE(changed.count(), 1);
        QCOMPARE(tasks.windows().size(), 4);
    }

    void windowsForApp_data()
    {
        QTest::addColumn<QString>("desktopId");
        QTest::addColumn<QStringList>("expected");

        QTest::newRow("par fichier .desktop") << "org.kde.konsole" << QStringList { "{k1}", "{k2}" };
        QTest::newRow("sans tenir compte de la casse") << "ORG.KDE.Dolphin" << QStringList { "{d1}" };
        QTest::newRow("par classe de ressource") << "steam" << QStringList { "{s1}" };
        QTest::newRow("classe aussi pour konsole") << "konsole" << QStringList { "{k1}", "{k2}" };
        QTest::newRow("application fermée") << "org.kde.kate" << QStringList {};
        QTest::newRow("identifiant vide") << "" << QStringList {};
    }

    void windowsForApp()
    {
        QFETCH(QString, desktopId);
        QFETCH(QStringList, expected);

        TaskManager tasks;
        tasks.setWindows(desktop());

        QCOMPARE(ids(tasks.windowsForApp(desktopId)), expected);
        QCOMPARE(tasks.isAppRunning(desktopId), !expected.isEmpty());
        QCOMPARE(tasks.windowForApp(desktopId), expected.value(0));
    }

    void activeApp()
    {
        TaskManager tasks;
        tasks.setWindows(desktop());

        QVERIFY(tasks.isAppActive("org.kde.konsole"));
        QVERIFY(!tasks.isAppActive("org.kde.dolphin"));
        QVERIFY(!tasks.isAppActive("org.kde.kate"));
        QVERIFY(!tasks.isAppActive(""));
    }

    void commandsGoToTheBridge()
    {
        TaskManager tasks;
        QSignalSpy commands(&tasks, &TaskManager::windowCommandRequested);

        tasks.minimizeWindow("{k1}");
        tasks.restoreWindow("{k2}");
        tasks.closeWindow("{d1}");
        // Clic sur le dock : met la fenêtre au premier plan
        tasks.toggleWindow("{s1}");

        QCOMPARE(commands.count(), 4);
        QCOMPARE(commands.at(0), (QVariantList { "minimize", "{k1}" }));
        QCOMPARE(commands.at(1), (QVariantList { "restore", "{k2}" }));
        QCOMPARE(commands.at(2), (QVariantList { "close", "{d1}" }));
        QCOMPARE(commands.at(3), (QVariantList { "restore", "{s1}" }));
    }

    void spatialStatesJoinTheWindows()
    {
        TaskManager tasks;
        tasks.setWindows(desktop());
        QSignalSpy changed(&tasks, &TaskManager::windowsChanged);

        const QVariantMap states {
            { "{k1}", QVariantMap { { "state", "focus" }, { "locked", true } } },
        };
        tasks.setSpatialStates(states);
        tasks.setSpatialStates(states);
        QCOMPARE(changed.count(), 1);

        const QVariantMap window = tasks.windowsForApp("org.kde.konsole").first().toMap();
        QCOMPARE(window.value("spatial").toString(), QStringLiteral("focus"));
        QVERIFY(window.value("spatialLocked").toBool());

        tasks.setSpatialStates({});
        QVERIFY(!tasks.windows().first().toMap().contains("spatial"));
    }

    void noCommandWithoutWindow()
    {
        TaskManager tasks;
        QSignalSpy commands(&tasks, &TaskManager::windowCommandRequested);

        tasks.minimizeWindow("");
        tasks.restoreWindow("");
        tasks.closeWindow("");
        tasks.toggleWindow("");

        QCOMPARE(commands.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestTaskManager)

#include "tst_taskmanager.moc"
