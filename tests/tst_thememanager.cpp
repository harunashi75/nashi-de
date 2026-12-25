#include "thememanager.h"

#include <QSignalSpy>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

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
    void firstStartDefaults()
    {
        ThemeManager firstStart;
        QCOMPARE(firstStart.mode(), QStringLiteral("dark"));
        QVERIFY(firstStart.dark());
        QCOMPARE(firstStart.palette(), QStringLiteral("pear"));
        QVERIFY(firstStart.spatial());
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

    // Le ciel par défaut ; le fond, les effets et la ville suivent Réglages
    void backgroundAndPlaceFollowOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;
        QCOMPARE(shell.background(), QStringLiteral("sky"));
        settingsApp.setBackground(QStringLiteral("nimporte"));
        QCOMPARE(settingsApp.background(), QStringLiteral("sky"));
        settingsApp.setBackground(QStringLiteral("image"));
        settingsApp.setSkyEffects(QStringLiteral("faint"));
        QTRY_COMPARE(shell.background(), QStringLiteral("image"));
        QTRY_COMPARE(shell.skyEffects(), QStringLiteral("faint"));

        settingsApp.setTemperatureUnit(QStringLiteral("fahrenheit"));
        QTRY_COMPARE(shell.temperatureUnit(), QStringLiteral("fahrenheit"));
        settingsApp.setTemperatureUnit(QStringLiteral("kelvin"));
        QCOMPARE(settingsApp.temperatureUnit(), QStringLiteral("fahrenheit"));

        QSignalSpy moved(&shell, &ThemeManager::placeChanged);
        settingsApp.setPlace(QStringLiteral("Paris"), 48.85, 2.35);
        QTRY_COMPARE(shell.city(), QStringLiteral("Paris"));
        QCOMPARE(shell.latitude(), 48.85);
        QVERIFY(moved.count() >= 1);

        // En auto, le soleil de la ville décide ; un choix clair ou sombre reste
        settingsApp.setAutoMode();
        QTRY_COMPARE(shell.mode(), QStringLiteral("auto"));
        QTRY_COMPARE(shell.dark(), !shell.sunUp());
        for (const double longitude : { 0.0, 180.0 }) {
            settingsApp.setPlace(QStringLiteral("Ailleurs"), 0, longitude);
            QCOMPARE(settingsApp.dark(), !settingsApp.sunUp());
        }
        settingsApp.setLightMode();
        for (const double longitude : { 0.0, 180.0 }) {
            settingsApp.setPlace(QStringLiteral("Ailleurs"), 0, longitude);
            QVERIFY(!settingsApp.dark());
        }
        settingsApp.setDarkMode();
        settingsApp.clearPlace();
        QTRY_VERIFY(shell.city().isEmpty());
        settingsApp.setBackground(QStringLiteral("sky"));
    }

    void paletteFollowsOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;

        shell.setPalette(QStringLiteral("pear"));
        QTRY_COMPARE(settingsApp.palette(), QStringLiteral("pear"));

        QSignalSpy spy(&shell, &ThemeManager::paletteChanged);

        settingsApp.setPalette(QStringLiteral("plum"));

        QTRY_COMPARE(shell.palette(), QStringLiteral("plum"));
        QVERIFY(spy.count() >= 1);

        // Et dans l'autre sens, plusieurs fois de suite (le fichier est
        // remplacé à chaque écriture)
        shell.setPalette(QStringLiteral("azure"));
        QTRY_COMPARE(settingsApp.palette(), QStringLiteral("azure"));

        settingsApp.setPalette(QStringLiteral("yuzu"));
        QTRY_COMPARE(shell.palette(), QStringLiteral("yuzu"));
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
        QVERIFY(!shell.highContrast());
        QCOMPARE(shell.displayTime(), 1);
        settingsApp.setHighContrast(true);
        settingsApp.setDisplayTime(3);
        settingsApp.setTextSize(120);
        QCOMPARE(settingsApp.textSize(), 115);
        QTRY_COMPARE(shell.textSize(), 115);
        QCOMPARE(settingsApp.displayTime(), 2);
        QTRY_VERIFY(shell.highContrast());
        QTRY_COMPARE(shell.displayTime(), 2);

        QTRY_COMPARE(shell.calmInterface(), settingsApp.calmInterface());
        QTRY_VERIFY(shell.reduceTransparency());
        QTRY_VERIFY(shell.reduceMotion());
        QVERIFY(calmSpy.count() >= 1);

        // Remise à zéro pour les autres tests
        settingsApp.setWallpaper({});
        settingsApp.setCalmInterface(false);
        settingsApp.setReduceTransparency(false);
        settingsApp.setReduceMotion(false);
        settingsApp.setHighContrast(false);
        settingsApp.setDisplayTime(1);
        settingsApp.setTextSize(100);
        QTRY_VERIFY(!shell.reduceMotion());
    }

    void desktopAndNotificationSettingsFollowOtherInstance()
    {
        ThemeManager shell;
        ThemeManager settingsApp;

        QVERIFY(shell.autoHideBars());
        QVERIFY(!shell.doNotDisturb());

        settingsApp.setAutoHideBars(false);
        QTRY_VERIFY(!shell.autoHideBars());

        shell.setDoNotDisturb(true);
        QTRY_VERIFY(settingsApp.doNotDisturb());
    }

    void rejectsUnknownPalette()
    {
        ThemeManager manager;
        manager.setPalette(QStringLiteral("azure"));

        manager.setPalette(QStringLiteral("rainbow"));
        QCOMPARE(manager.palette(), QStringLiteral("azure"));
    }

    // Les accents d'avant 0.4.0 deviennent le plus proche
    void migratesLegacyPalette()
    {
        ThemeManager manager;

        manager.setPalette(QStringLiteral("bubblegum"));
        QCOMPARE(manager.palette(), QStringLiteral("sakura"));
        manager.setPalette(QStringLiteral("lilac"));
        QCOMPARE(manager.palette(), QStringLiteral("pear"));
        manager.setPalette(QStringLiteral("sky"));
        QCOMPARE(manager.palette(), QStringLiteral("azure"));
    }

    // Le texte aux couleurs d'un accent se lit : au moins 4,5:1, sur le fond
    // sombre comme sur le clair (WCAG)
    void accentsAreReadable()
    {
        const auto luminance = [](const QColor &color) {
            const auto part = [](double c) { return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); };
            return 0.2126 * part(color.redF()) + 0.7152 * part(color.greenF()) + 0.0722 * part(color.blueF());
        };
        const auto contrast = [&](const QColor &a, const QColor &b) {
            const double x = luminance(a), y = luminance(b);
            return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
        };
        ThemeManager manager;
        QCOMPARE(manager.palettes().size(), 5);
        for (const QString &id : manager.palettes()) {
            QVERIFY2(contrast(manager.accentColors(true).value(id).value<QColor>(), QColor(0x1b1b1c)) >= 4.5, qPrintable(id));
            QVERIFY2(contrast(manager.accentColors(false).value(id).value<QColor>(), QColor(0xf1f0ec)) >= 4.5, qPrintable(id));
        }
    }
};

QTEST_MAIN(TestThemeManager)
#include "tst_thememanager.moc"
