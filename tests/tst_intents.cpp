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
        QTest::newRow("page") << u"page 3"_s << u"pdfpage:3"_s;
        QTest::newRow("page collée") << u"Page12"_s << u"pdfpage:12"_s;
        QTest::newRow("recherche PDF") << u"cherche « Budget » dans le rapport"_s << u"pdfsearch:Budget"_s;
        QTest::newRow("recherche PDF simple") << u"cherche Écarts dans le pdf"_s << u"pdfsearch:Écarts"_s;
        QTest::newRow("recherche PDF anglais") << u"search Totals in the pdf"_s << u"pdfsearch:Totals"_s;
        QTest::newRow("recherche sans document") << u"cherche budget"_s << QString();
        QTest::newRow("extraire") << u"extrais icones"_s << u"extract:icones"_s;
        QTest::newRow("extraire seul") << u"extrais"_s << QString();
        QTest::newRow("capture") << u"capture"_s << u"capture:screen"_s;
        QTest::newRow("capture de zone") << u"capture zone"_s << u"capture:region"_s;
        QTest::newRow("capture de fenêtre") << u"Capturer fenêtre"_s << u"capture:window"_s;
        QTest::newRow("cinéma") << u"cinéma"_s << u"cinema:"_s;
        QTest::newRow("plein écran") << u"plein écran"_s << u"cinema:"_s;
        QTest::newRow("sous-titres") << u"sous-titres"_s << u"subtitles:"_s;
        QTest::newRow("pause") << u"pause"_s << u"playpause:"_s;
        QTest::newRow("reprends la musique") << u"reprends la musique"_s << u"playpause:"_s;
        QTest::newRow("heure") << u"quelle heure"_s << u"time:"_s;
        QTest::newRow("date") << u"date"_s << u"time:"_s;
        QTest::newRow("début de mot") << u"datebook"_s << QString();
        QTest::newRow("agenda") << u"aujourd’hui"_s << u"agenda:"_s;
        QTest::newRow("système") << u"cpu"_s << u"system:"_s;
        QTest::newRow("ordinateur lent") << u"lent"_s << u"system:"_s;
        QTest::newRow("réseau") << u"wifi"_s << u"wifi:"_s;
        QTest::newRow("autre") << u"photos"_s << QString();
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
