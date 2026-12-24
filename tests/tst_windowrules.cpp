#include "windowrules.h"

#include <KConfig>
#include <KConfigGroup>

#include <QFile>
#include <QStandardPaths>
#include <QTest>

class TestWindowRules : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Configuration dans ~/.qttest : jamais celle de la session
        QStandardPaths::setTestModeEnabled(true);
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        QFile::remove(dir + QStringLiteral("/kwinrulesrc"));
        KConfig kwin(QStringLiteral("kwinrc"));
        KConfigGroup desktops = kwin.group(QStringLiteral("Desktops"));
        desktops.writeEntry("Number", 2);
        desktops.writeEntry("Id_1", QStringLiteral("aaaa"));
        desktops.writeEntry("Id_2", QStringLiteral("bbbb"));
        desktops.writeEntry("Name_2", QStringLiteral("Travail"));
        kwin.syncNow();
    }

    void savesEditsAndRemoves()
    {
        WindowRules rules;
        rules.setApplyToKWin(false);
        QVERIFY(rules.rules().isEmpty());
        QCOMPARE(rules.desktops().size(), 2);
        QCOMPARE(rules.desktops().at(1).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Travail"));

        QVERIFY(rules.save({ { QStringLiteral("app"), QString() }, { QStringLiteral("above"), true } }).isEmpty());

        const QString id = rules.save({
            { QStringLiteral("app"), QStringLiteral("org.nashi.Calculator") },
            { QStringLiteral("above"), true },
            { QStringLiteral("maximize"), true },
            { QStringLiteral("desktop"), QStringLiteral("bbbb") },
        });
        QVERIFY(!id.isEmpty());

        KConfig file(QStringLiteral("kwinrulesrc"));
        QCOMPARE(file.group(QStringLiteral("General")).readEntry("count", 0), 1);
        KConfigGroup group = file.group(id);
        QCOMPARE(group.readEntry("wmclass", QString()), QStringLiteral("org.nashi.Calculator"));
        QCOMPARE(group.readEntry("aboverule", 0), 2);
        QCOMPARE(group.readEntry("maximizevert", false), true);
        QCOMPARE(group.readEntry("maximizehorizrule", 0), 3);
        QCOMPARE(group.readEntry("desktops", QString()), QStringLiteral("bbbb"));

        // Une clé que Nashi ne gère pas (règle faite dans Plasma) reste en place
        group.writeEntry("opacityactive", 80);
        group.writeEntry("opacityactiverule", 2);
        file.syncNow();

        QVariantMap edited = WindowRules().rules().first().toMap();
        QCOMPARE(edited.value(QStringLiteral("above")).toBool(), true);
        QCOMPARE(edited.value(QStringLiteral("fullscreen")).toBool(), false);
        edited.insert(QStringLiteral("above"), false);
        edited.insert(QStringLiteral("desktop"), QString());
        QCOMPARE(rules.save(edited), id);

        file.reparseConfiguration();
        group = file.group(id);
        QVERIFY(!group.hasKey("above"));
        QVERIFY(!group.hasKey("desktops"));
        QCOMPARE(group.readEntry("maximizehoriz", false), true);
        QCOMPARE(group.readEntry("opacityactive", 0), 80);
        QCOMPARE(file.group(QStringLiteral("General")).readEntry("count", 0), 1);

        rules.remove(id);
        file.reparseConfiguration();
        QVERIFY(!file.group(id).exists());
        QCOMPARE(file.group(QStringLiteral("General")).readEntry("count", -1), 0);
        QVERIFY(rules.rules().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestWindowRules)
#include "tst_windowrules.moc"
