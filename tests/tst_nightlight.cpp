#include "nightlightsettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QStandardPaths>
#include <QTest>

class TestNightLight : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Configuration dans ~/.qttest : jamais celle de la session
        QStandardPaths::setTestModeEnabled(true);
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        QFile::remove(dir + QStringLiteral("/kwinrc"));
        QFile::remove(dir + QStringLiteral("/knighttimerc"));
    }

    void writesKWinAndNightTime()
    {
        NightLightSettings settings;
        QVERIFY(!settings.active());
        QCOMPARE(settings.mode(), QStringLiteral("Automatic"));
        QCOMPARE(settings.eveningBegin(), QStringLiteral("18:00"));

        settings.setActive(true);
        settings.setMode(QStringLiteral("Times"));
        settings.setEveningBegin(QStringLiteral("20:30"));
        settings.setMorningBegin(QStringLiteral("7:00"));
        settings.setTemperature(3456);

        KConfig kwin(QStringLiteral("kwinrc"));
        const KConfigGroup night = kwin.group(QStringLiteral("NightColor"));
        QCOMPARE(night.readEntry("Active", false), true);
        QCOMPARE(night.readEntry("Mode", QString()), QStringLiteral("DarkLight"));
        QCOMPARE(night.readEntry("NightTemperature", 0), 3400);

        KConfig nightTime(QStringLiteral("knighttimerc"));
        QCOMPARE(nightTime.group(QStringLiteral("General")).readEntry("Source", QString()), QStringLiteral("Times"));
        QCOMPARE(nightTime.group(QStringLiteral("Times")).readEntry("SunsetStart", QString()), QStringLiteral("20:30:00"));
        QCOMPARE(nightTime.group(QStringLiteral("Times")).readEntry("SunriseStart", QString()), QStringLiteral("07:00:00"));

        // Relu par une autre instance (une autre fenêtre de Réglages)
        NightLightSettings other;
        QCOMPARE(other.mode(), QStringLiteral("Times"));
        QCOMPARE(other.eveningBegin(), QStringLiteral("20:30"));
        QCOMPARE(other.morningBegin(), QStringLiteral("07:00"));
        QCOMPARE(other.temperature(), 3400);

        settings.setMode(QStringLiteral("Constant"));
        QCOMPARE(NightLightSettings().mode(), QStringLiteral("Constant"));
        settings.setMode(QStringLiteral("Automatic"));
        QCOMPARE(NightLightSettings().mode(), QStringLiteral("Automatic"));
        settings.setEveningBegin(QStringLiteral("25:00"));
        QCOMPARE(NightLightSettings().eveningBegin(), QStringLiteral("20:30"));
    }
};

QTEST_GUILESS_MAIN(TestNightLight)
#include "tst_nightlight.moc"
