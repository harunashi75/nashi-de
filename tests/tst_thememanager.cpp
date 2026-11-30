#include "thememanager.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QtTest>

// Le thème est partagé entre le shell et les apps par le fichier de
// réglages : une instance doit suivre ce qu'une autre y écrit.
class TestThemeManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Réglages dans ~/.qttest : ne touche pas la vraie config
        QStandardPaths::setTestModeEnabled(true);
    }

    void paletteFollowsOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;

        shell.setPalette(QStringLiteral("bubblegum"));
        QTRY_COMPARE(settingsApp.palette(), QStringLiteral("bubblegum"));

        QSignalSpy spy(&shell, &ThemeManager::paletteChanged);

        settingsApp.setPalette(QStringLiteral("mint"));

        QTRY_COMPARE(shell.palette(), QStringLiteral("mint"));
        QVERIFY(spy.count() >= 1);

        // Et dans l'autre sens, plusieurs fois de suite (le fichier est
        // remplacé à chaque écriture)
        shell.setPalette(QStringLiteral("sky"));
        QTRY_COMPARE(settingsApp.palette(), QStringLiteral("sky"));

        settingsApp.setPalette(QStringLiteral("bubblegum"));
        QTRY_COMPARE(shell.palette(), QStringLiteral("bubblegum"));
    }

    void rejectsUnknownPalette()
    {
        ThemeManager manager;
        manager.setPalette(QStringLiteral("sky"));

        manager.setPalette(QStringLiteral("rainbow"));
        QCOMPARE(manager.palette(), QStringLiteral("sky"));
    }
};

QTEST_MAIN(TestThemeManager)
#include "tst_thememanager.moc"
