// Demandes avec une valeur de la barre « Demande » (ui/launcher/intents.js).

#include <QFile>
#include <QJSEngine>
#include <QTest>

using namespace Qt::StringLiterals;

class TestIntents : public QObject
{
    Q_OBJECT

private slots:
    void parses_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");

        QTest::newRow("volume") << u"volume 30"_s << u"volume:30"_s;
        QTest::newRow("pour cent") << u"Son à 45 %"_s << u"volume:45"_s;
        QTest::newRow("borné") << u"volume 900"_s << u"volume:100"_s;
        QTest::newRow("luminosité") << u"Luminosité 2"_s << u"brightness:5"_s;
        QTest::newRow("accent") << u"accent menthe"_s << u"accent:mint"_s;
        QTest::newRow("accent inconnu") << u"accent taupe"_s << QString();
        QTest::newRow("mot seul") << u"volume"_s << QString();
        QTest::newRow("espace") << u"Nouvel espace Lecture"_s << u"newspace:Lecture"_s;
        QTest::newRow("espace sans nom") << u"nouvel espace"_s << u"newspace:"_s;
        QTest::newRow("espace anglais") << u"new space Music"_s << u"newspace:Music"_s;
        QTest::newRow("autre") << u"page 3"_s << QString();
    }

    void parses()
    {
        QFETCH(QString, text);
        QFETCH(QString, expected);

        QFile file(QStringLiteral(NASHI_SOURCE_DIR "/ui/launcher/intents.js"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QString source = QString::fromUtf8(file.readAll());
        source.remove(u".pragma library"_s);

        QJSEngine engine;
        QVERIFY(!engine.evaluate(source).isError());
        const QJSValue intent = engine.globalObject().property(u"parse"_s).call({ text });
        const QString result = intent.isNull() ? QString()
            : intent.property(u"kind"_s).toString() + u':' + intent.property(u"value"_s).toString();
        QCOMPARE(result, expected);
    }
};

QTEST_GUILESS_MAIN(TestIntents)
#include "tst_intents.moc"
