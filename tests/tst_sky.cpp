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
