#include "windowsettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QFile>
#include <QStandardPaths>
#include <QTest>

class TestWindowSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Configuration dans ~/.qttest : jamais celle de la session
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kwinrc"));
    }

    void writesKWinOptions()
    {
        WindowSettings settings;
        settings.setApplyToKWin(false);
        QCOMPARE(settings.options().value(QStringLiteral("edgeTiling")).toBool(), true);
        QCOMPARE(settings.options().value(QStringLiteral("hotCorner")).toBool(), true);
        QCOMPARE(settings.options().value(QStringLiteral("wobbly")).toBool(), false);

        settings.setOption(QStringLiteral("switcher"), QStringLiteral("nashi"));
        settings.setOption(QStringLiteral("allDesktops"), true);
        settings.setOption(QStringLiteral("edgeTiling"), false);
        settings.setOption(QStringLiteral("hotCorner"), false);
        settings.setOption(QStringLiteral("magiclamp"), true);
        settings.setOption(QStringLiteral("unknown"), true);

        KConfig kwin(QStringLiteral("kwinrc"));
        QCOMPARE(kwin.group(QStringLiteral("TabBox")).readEntry("LayoutName", QString()), QStringLiteral("nashi"));
        QCOMPARE(kwin.group(QStringLiteral("TabBox")).readEntry("DesktopMode", -1), 0);
        QCOMPARE(kwin.group(QStringLiteral("Windows")).readEntry("ElectricBorderTiling", true), false);
        QCOMPARE(kwin.group(QStringLiteral("Effect-overview")).readEntry("BorderActivate", 0), 9);
        QCOMPARE(kwin.group(QStringLiteral("Plugins")).readEntry("magiclampEnabled", false), true);
        // La lampe magique remplace la réduction par défaut
        QCOMPARE(kwin.group(QStringLiteral("Plugins")).readEntry("squashEnabled", true), false);
        QVERIFY(!kwin.group(QStringLiteral("Plugins")).hasKey("unknownEnabled"));

        WindowSettings other;
        QCOMPARE(other.options().value(QStringLiteral("switcher")).toString(), QStringLiteral("nashi"));
        QCOMPARE(other.options().value(QStringLiteral("allDesktops")).toBool(), true);
        QCOMPARE(other.options().value(QStringLiteral("hotCorner")).toBool(), false);
        QCOMPARE(other.options().value(QStringLiteral("magiclamp")).toBool(), true);
    }
};

QTEST_GUILESS_MAIN(TestWindowSettings)
#include "tst_windowsettings.moc"
