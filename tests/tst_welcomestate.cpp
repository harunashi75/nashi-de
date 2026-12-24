#include "welcomestate.h"

#include <QTemporaryDir>
#include <QTest>

class TestWelcomeState : public QObject
{
    Q_OBJECT

private slots:
    void newUserSeesWelcomeOnce()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath(QStringLiteral("desktop.conf")), QSettings::IniFormat);
        QVERIFY(WelcomeState::shouldShow(settings));
        // Tant qu'il n'est pas terminé, il revient
        QVERIFY(WelcomeState::shouldShow(settings));

        WelcomeState::markDone(settings);
        QVERIFY(!WelcomeState::shouldShow(settings));

        // Noté sur disque, pour le shell à la prochaine connexion
        QSettings reread(dir.filePath(QStringLiteral("desktop.conf")), QSettings::IniFormat);
        QVERIFY(!WelcomeState::shouldShow(reread));
    }

    void existingUserIsNotDisturbed()
    {
        QTemporaryDir dir;
        {
            QSettings settings(dir.filePath(QStringLiteral("desktop.conf")), QSettings::IniFormat);
            settings.setValue(QStringLiteral("appearance/palette"), QStringLiteral("azure"));
        }
        QSettings settings(dir.filePath(QStringLiteral("desktop.conf")), QSettings::IniFormat);
        QVERIFY(!WelcomeState::shouldShow(settings));
        QVERIFY(settings.value(QStringLiteral("welcome/done")).toBool());
    }
};

QTEST_GUILESS_MAIN(TestWelcomeState)
#include "tst_welcomestate.moc"
