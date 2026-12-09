#include "colorscheme.h"

#include <KConfig>
#include <KConfigGroup>

#include <QFile>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class TestColorScheme : public QObject
{
    Q_OBJECT

    const QString dark = QStringLiteral(NASHI_SOURCE_DIR "/data/color-schemes/NashiDark.colors");
    const QString light = QStringLiteral(NASHI_SOURCE_DIR "/data/color-schemes/NashiLight.colors");
    QString globalsPath;

private slots:
    void initTestCase()
    {
        // ~/.qttest : jamais le kdeglobals de la session
        QStandardPaths::setTestModeEnabled(true);
        globalsPath = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kdeglobals"_s;
    }

    void init()
    {
        QFile::remove(globalsPath);
        QFile file(globalsPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        // Réglages sans rapport, et une couleur périmée d'un autre schéma
        file.write("[General]\nfont=Inter,10\nColorScheme=BreezeDark\n\n"
                   "[Colors:View]\nBackgroundNormal=1,2,3\nObsoleteKey=9,9,9\n\n"
                   "[Icons]\nTheme=breeze\n");
    }

    void copiesSchemeLikePlasma()
    {
        KConfig globals(u"kdeglobals"_s, KConfig::SimpleConfig);
        bool changed = false;
        QVERIFY(NashiColorScheme::apply(dark, u"NashiDark"_s, globals, &changed));
        QVERIFY(changed);

        const KConfig scheme(dark, KConfig::SimpleConfig);
        KConfig written(globalsPath, KConfig::SimpleConfig);
        // Chaque groupe du schéma, sauf [General], est recopié à l'identique
        for (const QString &name : scheme.groupList()) {
            if (name == u"General"_s)
                continue;
            QCOMPARE(written.group(name).entryMap(), scheme.group(name).entryMap());
        }
        QCOMPARE(written.group(u"Colors:Header"_s).group(u"Inactive"_s).entryMap(),
                 scheme.group(u"Colors:Header"_s).group(u"Inactive"_s).entryMap());
        QVERIFY(!written.group(u"Colors:View"_s).hasKey("ObsoleteKey"));

        const KConfigGroup general = written.group(u"General"_s);
        QCOMPARE(general.readEntry("ColorScheme", QString()), u"NashiDark"_s);
        // Même empreinte que plasma-apply-colorscheme pour ce fichier
        QCOMPARE(general.readEntry("ColorSchemeHash", QString()), u"487ddf347163e3463b91bace1c625420d1d4c51a"_s);
        QCOMPARE(general.readEntry("font", QString()), u"Inter,10"_s);
        QCOMPARE(written.group(u"Icons"_s).readEntry("Theme", QString()), u"breeze"_s);
    }

    void skipsWhenAlreadyApplied()
    {
        {
            KConfig globals(u"kdeglobals"_s, KConfig::SimpleConfig);
            QVERIFY(NashiColorScheme::apply(dark, u"NashiDark"_s, globals));
        }
        KConfig globals(u"kdeglobals"_s, KConfig::SimpleConfig);
        bool changed = true;
        QVERIFY(NashiColorScheme::apply(dark, u"NashiDark"_s, globals, &changed));
        QVERIFY(!changed);
    }

    void switchesScheme()
    {
        {
            KConfig globals(u"kdeglobals"_s, KConfig::SimpleConfig);
            QVERIFY(NashiColorScheme::apply(dark, u"NashiDark"_s, globals));
        }
        KConfig globals(u"kdeglobals"_s, KConfig::SimpleConfig);
        bool changed = false;
        QVERIFY(NashiColorScheme::apply(light, u"NashiLight"_s, globals, &changed));
        QVERIFY(changed);
        const KConfig scheme(light, KConfig::SimpleConfig);
        KConfig written(globalsPath, KConfig::SimpleConfig);
        QCOMPARE(written.group(u"Colors:Window"_s).entryMap(), scheme.group(u"Colors:Window"_s).entryMap());
        QCOMPARE(written.group(u"General"_s).readEntry("ColorScheme", QString()), u"NashiLight"_s);
    }

    void refusesMissingFile()
    {
        KConfig globals(u"kdeglobals"_s, KConfig::SimpleConfig);
        QVERIFY(!NashiColorScheme::apply(u"/nonexistent/Nope.colors"_s, u"Nope"_s, globals));
    }
};

QTEST_GUILESS_MAIN(TestColorScheme)
#include "tst_colorscheme.moc"
