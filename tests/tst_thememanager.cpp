#include "thememanager.h"

#include <QSignalSpy>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

// Le thème est partagé entre le shell et les apps par le fichier de
// réglages : une instance doit suivre ce qu'une autre y écrit.
class TestThemeManager : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;

private slots:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_config.path());
    }

    // Les réglages de la maquette Nashi Vision 4 ; le bureau traditionnel
    // (barre classique, dock) se choisit
    void visionByDefault()
    {
        ThemeManager firstStart;
        QCOMPARE(firstStart.mode(), QStringLiteral("dark"));
        QVERIFY(firstStart.dark());
        QCOMPARE(firstStart.palette(), QStringLiteral("lilac"));
        QCOMPARE(firstStart.topStyle(), QStringLiteral("vision"));
        QCOMPARE(firstStart.bottomStyle(), QStringLiteral("bar"));
        QVERIFY(firstStart.spatial());
        QVERIFY(firstStart.airiAvatar());
        QVERIFY(firstStart.airiNotifications());
    }

    void autoModeFollowsTheHour()
    {
        QVERIFY(ThemeManager::isDarkAt(6, 7, 19));
        QVERIFY(!ThemeManager::isDarkAt(7, 7, 19));
        QVERIFY(!ThemeManager::isDarkAt(18, 7, 19));
        QVERIFY(ThemeManager::isDarkAt(19, 7, 19));
        // Plage claire passant minuit
        QVERIFY(!ThemeManager::isDarkAt(2, 22, 6));
        QVERIFY(ThemeManager::isDarkAt(12, 22, 6));

        ThemeManager shell;
        ThemeManager settingsApp;
        settingsApp.setLightHour(8);
        settingsApp.setDarkHour(20);
        QTRY_COMPARE(shell.lightHour(), 8);
        QTRY_COMPARE(shell.darkHour(), 20);
    }

    void paletteFollowsOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;

        shell.setPalette(QStringLiteral("lilac"));
        QTRY_COMPARE(settingsApp.palette(), QStringLiteral("lilac"));

        QSignalSpy spy(&shell, &ThemeManager::paletteChanged);

        settingsApp.setPalette(QStringLiteral("mint"));

        QTRY_COMPARE(shell.palette(), QStringLiteral("mint"));
        QVERIFY(spy.count() >= 1);

        // Et dans l'autre sens, plusieurs fois de suite (le fichier est
        // remplacé à chaque écriture)
        shell.setPalette(QStringLiteral("sky"));
        QTRY_COMPARE(settingsApp.palette(), QStringLiteral("sky"));

        settingsApp.setPalette(QStringLiteral("sun"));
        QTRY_COMPARE(shell.palette(), QStringLiteral("sun"));
    }

    void wallpaperAndAccessibilityFollowOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;

        // Les sélecteurs de fichiers renvoient une URL file://
        settingsApp.setWallpaper(QStringLiteral("file:///tmp/fond%20nashi.png"));
        QCOMPARE(settingsApp.wallpaper(), QStringLiteral("/tmp/fond nashi.png"));
        QTRY_COMPARE(shell.wallpaper(), QStringLiteral("/tmp/fond nashi.png"));

        // Les anciens fonds unis et dégradés redeviennent Nashi Flow
        settingsApp.setWallpaper(QStringLiteral("color:#e9f5f1"));
        QCOMPARE(settingsApp.wallpaper(), QString());
        QTRY_COMPARE(shell.wallpaper(), QString());
        settingsApp.setWallpaper(QStringLiteral("flow:dark"));
        QTRY_COMPARE(shell.wallpaper(), QStringLiteral("flow:dark"));

        QVERIFY(!shell.skyFollowsHour());
        settingsApp.setSkyFollowsHour(true);
        QTRY_VERIFY(shell.skyFollowsHour());
        settingsApp.setSkyFollowsHour(false);
        QTRY_VERIFY(!shell.skyFollowsHour());

        QSignalSpy calmSpy(&shell, &ThemeManager::calmInterfaceChanged);

        settingsApp.setCalmInterface(!shell.calmInterface());
        settingsApp.setReduceTransparency(true);
        settingsApp.setReduceMotion(true);

        QTRY_COMPARE(shell.calmInterface(), settingsApp.calmInterface());
        QTRY_VERIFY(shell.reduceTransparency());
        QTRY_VERIFY(shell.reduceMotion());
        QVERIFY(calmSpy.count() >= 1);

        // Remise à zéro pour les autres tests
        settingsApp.setWallpaper({});
        settingsApp.setCalmInterface(false);
        settingsApp.setReduceTransparency(false);
        settingsApp.setReduceMotion(false);
        QTRY_VERIFY(!shell.reduceMotion());
    }

    void desktopAndNotificationSettingsFollowOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;

        QVERIFY(shell.autoHideBars());
        QVERIFY(shell.autoSpaces());
        QVERIFY(shell.desktopClock());
        QVERIFY(shell.allScreens());
        QCOMPARE(shell.dockSize(), 48);
        QCOMPARE(shell.bottomStyle(), QStringLiteral("bar"));
        QVERIFY(!shell.doNotDisturb());
        QVERIFY(shell.notificationBanners());

        settingsApp.setAutoHideBars(false);
        settingsApp.setAutoSpaces(false);
        settingsApp.setDesktopClock(false);
        settingsApp.setAllScreens(false);
        settingsApp.setDockSize(80);
        settingsApp.setNotificationBanners(false);

        QTRY_VERIFY(!shell.autoHideBars());
        QTRY_VERIFY(!shell.autoSpaces());
        QTRY_VERIFY(!shell.desktopClock());
        QTRY_VERIFY(!shell.allScreens());
        QTRY_COMPARE(shell.dockSize(), 64);
        QTRY_VERIFY(!shell.notificationBanners());

        shell.setDoNotDisturb(true);
        QTRY_VERIFY(settingsApp.doNotDisturb());
        QCOMPARE(settingsApp.dockSize(), 64);

        settingsApp.setBottomStyle(QStringLiteral("n’importe quoi"));
        QCOMPARE(settingsApp.bottomStyle(), QStringLiteral("bar"));
        settingsApp.setBottomStyle(QStringLiteral("dock"));
        QTRY_COMPARE(shell.bottomStyle(), QStringLiteral("dock"));

        QCOMPARE(shell.topStyle(), QStringLiteral("vision"));
        settingsApp.setTopStyle(QStringLiteral("n’importe quoi"));
        QCOMPARE(settingsApp.topStyle(), QStringLiteral("vision"));
        settingsApp.setTopStyle(QStringLiteral("classic"));
        QTRY_COMPARE(shell.topStyle(), QStringLiteral("classic"));
    }

    void rejectsUnknownPalette()
    {
        ThemeManager manager;
        manager.setPalette(QStringLiteral("sky"));

        manager.setPalette(QStringLiteral("rainbow"));
        QCOMPARE(manager.palette(), QStringLiteral("sky"));
    }

    // Avant Nashi DE 1.1, l'accent rose s'appelait "bubblegum"
    void migratesLegacyPalette()
    {
        ThemeManager manager;

        manager.setPalette(QStringLiteral("bubblegum"));
        QCOMPARE(manager.palette(), QStringLiteral("rose"));
    }
};

QTEST_MAIN(TestThemeManager)
#include "tst_thememanager.moc"
