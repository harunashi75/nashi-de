#include "gesturesettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QFile>
#include <QStandardPaths>
#include <QTest>

class TestGestureSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Configuration dans ~/.qttest : jamais celle de la session
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kwinrc"));
    }

    void defaults()
    {
        GestureSettings settings;
        QVERIFY(settings.enabled());
        QCOMPARE(settings.gestures().size(), 4);
        QCOMPARE(settings.actions().value(QStringLiteral("swipeUp")).toString(), QStringLiteral("launcher"));
        QCOMPARE(settings.actions().value(QStringLiteral("swipeDown")).toString(), QStringLiteral("desktop"));
        QCOMPARE(settings.actions().value(QStringLiteral("pinchIn")).toString(), QStringLiteral("windows"));
        QCOMPARE(settings.actions().value(QStringLiteral("pinchOut")).toString(), QStringLiteral("none"));
    }

    void writesKWinConfig()
    {
        GestureSettings settings;
        settings.setApplyToKWin(false);
        settings.setAction(QStringLiteral("swipeDown"), QStringLiteral("minimize"));
        settings.setAction(QStringLiteral("pinchOut"), QStringLiteral("overview"));
        // Ignorés : geste ou action inconnus
        settings.setAction(QStringLiteral("swipeLeft"), QStringLiteral("overview"));
        settings.setAction(QStringLiteral("swipeUp"), QStringLiteral("explode"));
        settings.setEnabled(false);

        KConfig kwin(QStringLiteral("kwinrc"));
        const KConfigGroup script = kwin.group(QStringLiteral("Script-nashi-gestures"));
        QCOMPARE(script.readEntry("swipeDown", QString()), QStringLiteral("minimize"));
        QCOMPARE(script.readEntry("pinchOut", QString()), QStringLiteral("overview"));
        QVERIFY(!script.hasKey("swipeLeft"));
        QVERIFY(!script.hasKey("swipeUp"));
        QCOMPARE(kwin.group(QStringLiteral("Plugins")).readEntry("nashi-gesturesEnabled", true), false);

        GestureSettings other;
        QVERIFY(!other.enabled());
        QCOMPARE(other.actions().value(QStringLiteral("swipeDown")).toString(), QStringLiteral("minimize"));
        QCOMPARE(other.actions().value(QStringLiteral("swipeUp")).toString(), QStringLiteral("launcher"));
    }
};

QTEST_GUILESS_MAIN(TestGestureSettings)
#include "tst_gesturesettings.moc"
