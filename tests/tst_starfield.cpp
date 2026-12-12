#include "starfield.h"

#include <QTest>

#include <cmath>

class StarFieldTest : public QObject
{
    Q_OBJECT

    static qreal length(const QPointF &point) { return std::hypot(point.x(), point.y()); }

    static void run(StarField &stars, qreal seconds)
    {
        for (int i = 0; i < seconds * 60; ++i)
            stars.advance(1.0 / 60);
    }

private slots:
    void fleesThenComesBack()
    {
        StarField stars;
        stars.setSize({ 800, 600 });
        QVERIFY(stars.count() > 100);

        const QPointF pointer = stars.starAt(0) + QPointF(30, 0);
        stars.setPointer(pointer);
        stars.setHovering(true);
        run(stars, 0.3);
        QVERIFY(length(stars.starAt(0) - pointer) > 45);

        stars.setHovering(false);
        run(stars, 5);
        QVERIFY(length(stars.offsetAt(0)) < 1);
    }

    void blackHolePulls()
    {
        StarField stars;
        stars.setSize({ 800, 600 });
        stars.setPointer({ 400, 300 });
        const auto crowd = [&stars] {
            int close = 0;
            for (int i = 0; i < stars.count(); ++i)
                close += length(stars.starAt(i) - QPointF(400, 300)) < 120;
            return close;
        };
        const int before = crowd();
        stars.setHolding(true);
        run(stars, 1.5);
        QVERIFY(crowd() > before);

        stars.setHolding(false);
        run(stars, 6);
        QVERIFY(length(stars.offsetAt(0)) < 1);
    }
};

QTEST_MAIN(StarFieldTest)
#include "tst_starfield.moc"
