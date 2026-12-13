#include "calculator.h"

#include <QLocale>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class CalculatorTest : public QObject
{
    Q_OBJECT

    static void type(Calculator &calculator, const QString &keys)
    {
        for (const QChar key : keys)
            calculator.press(key);
    }

private slots:
    // L'affichage suit la langue : on fixe le français, langue source
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void decimalPointFollowsLocale()
    {
        QCOMPARE(Calculator::pretty(u"0.5*2"_s), u"0,5×2"_s);
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(Calculator::pretty(u"0.5*2"_s), u"0.5×2"_s);
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void evaluates_data()
    {
        QTest::addColumn<QString>("expression");
        QTest::addColumn<QString>("result");
        QTest::newRow("priority") << "2+3*4" << "14";
        QTest::newRow("brackets") << "(2+3)*4" << "20";
        QTest::newRow("rounding") << "0.1+0.2" << "0.3";
        QTest::newRow("percent") << "200*15%" << "30";
        QTest::newRow("unary") << "-(5)+-2" << "-7";
        QTest::newRow("negative zero") << "-(0)" << "0";
        QTest::newRow("exponent") << "1e+15*2" << "2e+15";
        QTest::newRow("division by zero") << "1/0" << "";
        QTest::newRow("incomplete") << "2+" << "";
        QTest::newRow("unclosed") << "(2" << "";
        QTest::newRow("two dots") << "1.2.3" << "";
        QTest::newRow("implicit product") << "2(3)" << "";
    }

    void evaluates()
    {
        QFETCH(QString, expression);
        QFETCH(QString, result);
        QCOMPARE(Calculator::evaluate(expression).value_or(QString()), result);
    }

    void keysAndHistory()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("history.ini");
        Calculator calculator(path);
        type(calculator, "6*7=");
        QCOMPARE(calculator.display(), "42");
        QCOMPARE(calculator.previous(), "6×7 =");
        type(calculator, "+1="); // un opérateur continue le résultat
        QCOMPARE(calculator.display(), "43");
        type(calculator, "5"); // un chiffre recommence
        QCOMPARE(calculator.display(), "5");
        calculator.press("±");
        QCOMPARE(calculator.display(), "−(5)");
        type(calculator, "C1/0=");
        QCOMPARE(calculator.display(), "Erreur");
        calculator.press("⌫");
        QCOMPARE(calculator.display(), "0");

        type(calculator, "05+00.5+100");
        QCOMPARE(calculator.display(), "5+0,5+100");
        type(calculator, "C");

        Calculator reread(path);
        QCOMPARE(reread.history().size(), 2);
        reread.recall(1);
        QCOMPARE(reread.display(), "42");
        reread.clearHistory();
        QVERIFY(Calculator(path).history().isEmpty());
    }

    void computeAtOnce()
    {
        QTemporaryDir dir;
        Calculator calculator(dir.filePath("history.ini"));
        QVERIFY(calculator.compute(u"15 % de 80"_s));
        QCOMPARE(calculator.display(), "12");
        QVERIFY(calculator.compute(u"12 × 3,5"_s));
        QVERIFY(calculator.compute(u"(10)−(-4)"_s));
        QCOMPARE(calculator.history().size(), 3);
        QVERIFY(!calculator.compute(u"1/0"_s));
        QVERIFY(!calculator.compute(u"bonjour"_s));
        QCOMPARE(calculator.history().size(), 3);
        calculator.forget(0);
        QCOMPARE(calculator.history().size(), 2);
        QCOMPARE(calculator.history().first().toMap().value("result").toString(), "42");
    }
};

QTEST_GUILESS_MAIN(CalculatorTest)
#include "tst_calculator.moc"
