#include "services/screenorderlogic.h"

#include <QTest>

using ScreenOrderLogic::Output;

class TestScreenOrder : public QObject
{
    Q_OBJECT

private slots:
    void primaryIsLowestPriority()
    {
        QCOMPARE(ScreenOrderLogic::primary({ { "DP-1", true, 2 }, { "HDMI-A-1", true, 1 } }),
            QStringLiteral("HDMI-A-1"));
        // Écran éteint ou sans priorité : jamais principal
        QCOMPARE(ScreenOrderLogic::primary({ { "eDP-1", false, 1 }, { "DP-1", true, 2 }, { "DP-2", true, 0 } }),
            QStringLiteral("DP-1"));
        QCOMPARE(ScreenOrderLogic::primary({ { "DP-1", true, 0 } }), QString());
        QCOMPARE(ScreenOrderLogic::primary({}), QString());
    }

    void primaryComesFirst()
    {
        const QStringList screens { "eDP-1", "DP-1", "DP-2" };
        QCOMPARE(ScreenOrderLogic::ordered(screens, "DP-2"), (QStringList { "DP-2", "eDP-1", "DP-1" }));
        QCOMPARE(ScreenOrderLogic::ordered(screens, "eDP-1"), screens);
        // Principal inconnu de Qt : ordre inchangé, le premier sert
        QCOMPARE(ScreenOrderLogic::ordered(screens, "HDMI-A-1"), screens);
        QCOMPARE(ScreenOrderLogic::ordered(screens, QString()), screens);
    }
};

QTEST_GUILESS_MAIN(TestScreenOrder)
#include "tst_screenorder.moc"
