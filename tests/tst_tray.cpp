#include <QTest>

#include "services/trayservice.h"

class TrayTest : public QObject
{
    Q_OBJECT

    static QVariantMap entry(int id, const QString &label, bool enabled = true)
    {
        return {{"id", id}, {"label", label}, {"enabled", enabled},
                {"separator", false}, {"submenu", false}};
    }

private slots:
    void quitEntry_data()
    {
        QTest::addColumn<QString>("label");
        QTest::addColumn<bool>("found");
        QTest::newRow("discord") << "Discordを終了" << true;
        QTest::newRow("steam") << "Exit Steam" << true;
        QTest::newRow("fr") << "Quitter" << true;
        QTest::newRow("réglages") << "Edit Firewall Settings..." << false;
        QTest::newRow("sortie") << "Exit_fullscreen" << false;
    }

    void quitEntry()
    {
        QFETCH(QString, label);
        QFETCH(bool, found);
        QCOMPARE(TrayService::quitEntry({entry(7, label)}), found ? 7 : -1);
    }

    void lastOneWins()
    {
        QCOMPARE(TrayService::quitEntry({entry(1, "Exit the Gungeon"), entry(2, "Exit Steam")}), 2);
        QCOMPARE(TrayService::quitEntry({entry(3, "Quit", false)}), -1);
    }
};

QTEST_GUILESS_MAIN(TrayTest)
#include "tst_tray.moc"
