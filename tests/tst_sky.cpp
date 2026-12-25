#include "sky.h"

#include <QTest>

// Le ciel de Calme Horizon : des étoiles qui scintillent, de rares comètes, et
// rien qui bouge quand il est figé.
class SkyTest : public QObject
{
    Q_OBJECT

private slots:
    void starsFollowTheSize()
    {
        Sky sky;
        sky.setSize(QSizeF(1600, 900));
        QCOMPARE(sky.starCount(), 160);
        sky.setSize(QSizeF(900, 900));
        QCOMPARE(sky.starCount(), 90);
    }

    void starsTwinkle()
    {
        Sky sky;
        sky.setSize(QSizeF(1600, 900));
        const qreal before = sky.brightness(0);
        sky.advance(700);
        QVERIFY(!qFuzzyCompare(sky.brightness(0), before));
        for (int i = 0; i < sky.starCount(); ++i) {
            QVERIFY(sky.brightness(i) >= 0);
            QVERIFY(sky.brightness(i) <= 1);
        }
    }

    void cometsPassAndLeave()
    {
        Sky sky;
        sky.setSize(QSizeF(1600, 900));
        int seen = 0;
        for (int t = 0; t < 60000; t += 50) {
            sky.advance(50);
            seen = std::max(seen, sky.cometCount());
        }
        QVERIFY(seen >= 1);
        QVERIFY(seen <= 3);
        // Figé : les comètes en vol disparaissent
        sky.setStill(true);
        QCOMPARE(sky.cometCount(), 0);
    }

    // En sombre, le ciel reste foncé à toute heure et par tous les temps ; en
    // clair, il reste clair : le texte garde son contraste
    void brightnessFollowsTheTheme()
    {
        for (int height = -90; height <= 90; height += 2) {
            for (const char *weather : { "", "clear", "veil", "clouds", "rain", "snow", "storm", "fog" }) {
                const qreal cover = Sky::airOf(QString::fromLatin1(weather)).cover;
                for (int end : { 0, 1 }) {
                    QVERIFY(Sky::colorAt(height, 0, cover, end).lightnessF() < 0.2);
                    QVERIFY(Sky::colorAt(height, 1, cover, end).lightnessF() > 0.8);
                }
            }
        }
    }

    void weatherFadesIn()
    {
        Sky sky;
        sky.setSize(QSizeF(1600, 900));
        sky.setScenery(true);
        sky.setSunHeight(30);
        QVERIFY(!sky.lively());
        sky.setWeather(QStringLiteral("rain"));
        sky.advance(1000);
        QVERIFY(sky.air().rain > 0 && sky.air().rain < 1);
        for (int i = 0; i < 100; ++i)
            sky.advance(50);
        QCOMPARE(sky.air().rain, 1.0);
        QVERIFY(sky.lively());
        // Une fenêtre s'ouvre, sur un ciel gris de jour : tout finit par se figer
        sky.setWeather(QStringLiteral("clouds"));
        sky.setRunning(false);
        for (int i = 0; i < 100; ++i)
            sky.advance(50);
        QVERIFY(!sky.lively());
        // De jour ou sous les nuages, pas de comète
        QCOMPARE(sky.cometCount(), 0);
    }

    void stillSkyStaysStill()
    {
        Sky sky;
        sky.setSize(QSizeF(1600, 900));
        sky.setStill(true);
        const qreal before = sky.brightness(3);
        for (int t = 0; t < 30000; t += 50)
            sky.advance(50);
        QCOMPARE(sky.brightness(3), before);
        QCOMPARE(sky.cometCount(), 0);
    }
};

QTEST_MAIN(SkyTest)
#include "tst_sky.moc"
