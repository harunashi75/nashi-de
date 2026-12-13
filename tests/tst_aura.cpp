#include "aura.h"

#include <QTest>

#include <cmath>

// Nashi Aura : chaque humeur a son but, l'aura y glisse, et sa lumière se voit
// ou s'efface comme la maquette (design/calme/aura.html) le veut.
class AuraTest : public QObject
{
    Q_OBJECT

    static void run(Aura &aura, qreal seconds)
    {
        for (qreal t = 0; t < seconds; t += 0.05)
            aura.advance(0.05);
    }

    // Lumière moyenne de l'image au-dessus du fond
    static qreal glow(const Aura &aura)
    {
        const QImage image = aura.render(QSize(80, 45));
        const QColor background = aura.background();
        qreal sum = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                sum += std::abs(c.redF() - background.redF()) + std::abs(c.greenF() - background.greenF())
                    + std::abs(c.blueF() - background.blueF());
            }
        }
        return sum / (image.width() * image.height());
    }

private slots:
    void restBreathes()
    {
        Aura aura;
        QCOMPARE(aura.mood(), QStringLiteral("rest"));
        QVERIFY(glow(aura) > 0.02);
        // Elle bouge : deux instants ne se ressemblent pas
        const QImage before = aura.render(QSize(80, 45));
        run(aura, 2);
        QVERIFY(aura.render(QSize(80, 45)) != before);
    }

    void focusAlmostVanishes()
    {
        Aura aura;
        const qreal rest = glow(aura);
        aura.setMood(QStringLiteral("focus"));
        run(aura, 10);
        QVERIFY(std::abs(aura.current().intensity - 0.07) < 0.01);
        QVERIFY(glow(aura) < rest * 0.2);
    }

    void activityDims()
    {
        Aura aura;
        aura.setMood(QStringLiteral("activity"));
        run(aura, 8);
        QVERIFY(aura.current().intensity < 0.4);
        QVERIFY(aura.current().intensity > 0.2);
    }

    void listeningRises()
    {
        Aura aura;
        const qreal rest = glow(aura);
        aura.setMood(QStringLiteral("listening"));
        run(aura, 8);
        QVERIFY(aura.current().listen > 0.95);
        QVERIFY(glow(aura) > rest);
    }

    void executingRipples()
    {
        Aura aura;
        aura.setMood(QStringLiteral("executing"));
        run(aura, 0.1);
        QVERIFY(aura.waves() > 0);
        aura.setMood(QStringLiteral("rest"));
        run(aura, 6);
        QCOMPARE(aura.waves(), 0);
    }

    void notificationPulsesThenFades()
    {
        Aura aura;
        aura.pulse(0.5, 0.6);
        QCOMPARE(aura.waves(), 1);
        run(aura, 3);
        QCOMPARE(aura.waves(), 0);
    }

    void nightIsDeeperAndSlower()
    {
        const Aura::Params day = Aura::target(QStringLiteral("rest"), false);
        const Aura::Params night = Aura::target(QStringLiteral("rest"), true);
        QVERIFY(night.period > day.period);
        QVERIFY(night.drift < day.drift);
        QVERIFY(night.intensity < day.intensity);
        QCOMPARE(night.night, 1.0);
    }

    // La vie ambiante revient lentement, pas d'un coup
    void ambientReturnsSlowly()
    {
        Aura aura;
        aura.setMood(QStringLiteral("focus"));
        run(aura, 10);
        aura.setMood(QStringLiteral("ambient"));
        run(aura, 1.5);
        QVERIFY(aura.current().intensity < 0.5);
        run(aura, 30);
        QVERIFY(aura.current().intensity > 1.0);
    }

    // Animations coupées : immobile, sans ondes
    void stillStaysStill()
    {
        Aura aura;
        aura.setStill(true);
        aura.pulse(0.5, 0.5);
        aura.setMood(QStringLiteral("executing"));
        aura.advance(0.05);
        QCOMPARE(aura.waves(), 0);
        const QImage before = aura.render(QSize(80, 45));
        run(aura, 2);
        QCOMPARE(aura.render(QSize(80, 45)), before);
    }
};

QTEST_MAIN(AuraTest)
#include "tst_aura.moc"
