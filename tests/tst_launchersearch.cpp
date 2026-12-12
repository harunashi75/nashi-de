#include "launchersearch.h"

#include <QDir>
#include <QFile>
#include <QLocale>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestLauncherSearch : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void evaluates_data()
    {
        QTest::addColumn<QString>("expression");
        QTest::addColumn<double>("expected");
        QTest::newRow("priorité") << "2+3*4" << 14.0;
        QTest::newRow("parenthèses") << "(2+3)*4" << 20.0;
        QTest::newRow("virgule") << "1,5 * 2" << 3.0;
        QTest::newRow("puissance") << "2^3^2" << 512.0;
        QTest::newRow("signe") << "-2^2" << -4.0;
        QTest::newRow("symboles") << "6 × 7 ÷ 2" << 21.0;
        QTest::newRow("modulo") << "17 % 5" << 2.0;
        QTest::newRow("racine") << "sqrt(16) + abs(-1)" << 5.0;
        QTest::newRow("égal") << "= 10/4" << 2.5;
    }

    void evaluates()
    {
        QFETCH(QString, expression);
        QFETCH(double, expected);
        const auto value = LauncherSearch::evaluate(expression);
        QVERIFY(value.has_value());
        QCOMPARE(*value, expected);
    }

    void rejectsInvalid()
    {
        for (const char *text : { "2+", "(1", "1/0", "sqrt(-1)", "foo(2)", "2 3", "" })
            QVERIFY2(!LauncherSearch::evaluate(QString::fromUtf8(text)), text);
    }

    void calculatesOnlyRealCalculations()
    {
        LauncherSearch search;
        QCOMPARE(search.calculate(QStringLiteral("2024")), QString());
        const std::pair<const char *, const char *> spoken[] = {
            { "combien font 12 fois 4 ?", "48" }, { "calcule 10 divisé par 4", "2,5" },
            { "15 % de 80", "12" }, { "racine carrée de 81", "9" }, { "5 au carré", "25" },
            { "what is 7 minus 2 plus 1", "6" }, { "2 puissance 8", "256" }, { "3 x 4", "12" },
        };
        for (const auto &[text, result] : spoken)
            QCOMPARE(search.calculate(QString::fromUtf8(text)), QString::fromUtf8(result));
        // Des mots qui ne sont pas un calcul
        QCOMPARE(search.calculate(QStringLiteral("combien de place il reste")), QString());
        QCOMPARE(search.calculate(QStringLiteral("1920x1080")), QString());
        QCOMPARE(search.calculate(QStringLiteral("firefox")), QString());
        QCOMPARE(search.calculate(QStringLiteral("e")), QString());
        QCOMPARE(search.calculate(QStringLiteral("1000*12")), QStringLiteral("12 000"));
        QCOMPARE(search.calculate(QStringLiteral("1/4")), QStringLiteral("0,25"));
        QCOMPARE(search.calculate(QStringLiteral("0.1+0.2")), QStringLiteral("0,3"));
    }

    void findsRecentThenNearFiles()
    {
        QTemporaryDir home;
        QDir root(home.path());
        QVERIFY(root.mkpath(QStringLiteral("Documents/projet/node_modules")));
        QVERIFY(root.mkpath(QStringLiteral(".cache")));
        const auto touch = [&](const QString &name) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        };
        touch(QStringLiteral("Documents/projet/Rapport-final.odt"));
        touch(QStringLiteral("Documents/projet/node_modules/rapport.js"));
        touch(QStringLiteral(".cache/rapport.tmp"));
        touch(QStringLiteral("rapport.txt"));
        touch(QStringLiteral("autre.txt"));

        const QString recent = root.filePath(QStringLiteral("recently-used.xbel"));
        QFile xbel(recent);
        QVERIFY(xbel.open(QIODevice::WriteOnly));
        xbel.write(QStringLiteral("<?xml version=\"1.0\"?><xbel><bookmark href=\"%1\"/></xbel>")
                       .arg(QUrl::fromLocalFile(root.filePath(QStringLiteral("Documents/projet/Rapport-final.odt"))).toString())
                       .toUtf8());
        xbel.close();

        const QStringList found = LauncherSearch::findFiles(home.path(), recent, QStringLiteral("RAPPORT"), 10);
        QCOMPARE(found, QStringList({
            root.filePath(QStringLiteral("Documents/projet/Rapport-final.odt")),
            root.filePath(QStringLiteral("rapport.txt")),
        }));
        QCOMPARE(LauncherSearch::findFiles(home.path(), recent, QStringLiteral("rapport"), 1).size(), 1);
    }

    void searchesInBackground()
    {
        LauncherSearch search;
        QSignalSpy spy(&search, &LauncherSearch::filesChanged);
        search.searchFiles(QStringLiteral("a"));
        QVERIFY(search.files().isEmpty());
        QVERIFY(!search.searchingFiles());
        search.searchFiles(QStringLiteral("zzzz-introuvable-nashi"));
        QVERIFY(search.searchingFiles());
        QTRY_VERIFY_WITH_TIMEOUT(!search.searchingFiles(), 20000);
        QVERIFY(search.files().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestLauncherSearch)
#include "tst_launchersearch.moc"
